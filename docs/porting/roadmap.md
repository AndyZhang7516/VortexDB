# ClickHouse Type / DataType / Columns 移植路线图

> 目标：将 ClickHouse 的 `Type`、`DataType`、`Columns` 模块移植到 VortexDB 项目中，作为自包含的基础类型/列存储层。
> 原则：先不管第三方库（boost、Poco、fmt、ICU、lz4 等），优先剥离 ClickHouse 内部跨模块依赖。
> 源码基线：`/home/andy/lib/ClickHouse-master`

---

## 一、总体策略

```text
┌─────────────────────────────────────────────────────────────────────┐
│  阶段 0：规划与清单  →  阶段 1：基础设施替换  →  阶段 2：核心移植  →  阶段 3：验证  │
└─────────────────────────────────────────────────────────────────────┘
```

1. **阶段 0（当前）**：产出 `roadmap.md`、`file_manifest.md`、`dependency_removal.md`。
2. **阶段 1**：在当前项目中重写或替换 ClickHouse 底层基础设施（`COW`、`PODArray`、`Exception`、`SipHash`、读写 Buffer 等）。
3. **阶段 2**：按“Type → DataType → Serialization → Column”顺序移植第一批核心文件，边移植边移除/替换内部依赖。
4. **阶段 3**：编写最小单元测试，确保可编译、可运行，并持续扩展类型覆盖。

---

## 二、分阶段计划

### 阶段 0：规划与清单（已完成 / 进行中）

- [x] 梳理 ClickHouse `Type`、`DataType`、`Columns` 源码结构
- [x] 产出移植文件清单 `docs/porting/file_manifest.md`
- [ ] 产出需要移除/替换的内部依赖清单 `docs/porting/dependency_removal.md`
- [ ] 设计 VortexDB 的目标目录结构

### 阶段 1：基础设施替换

ClickHouse 的这些模块高度依赖其内部基础设施。移植时**不直接搬运**以下文件，而是在 VortexDB 中实现等价简化版：

| ClickHouse 依赖 | VortexDB 替代方案 | 说明 |
|----------------|------------------|------|
| `src/Common/COW.h` | `src/Common/COW.h` | 自定义 copy-on-write 侵入式引用计数 |
| `src/Common/PODArray.h` | `src/Common/PODArray.h` | 简化版 `PaddedPODArray`，可用 `std::vector` 作为底层 |
| `src/Common/Exception.h` | `src/Common/Exception.h` | 自定义异常类，去掉 Poco |
| `src/Common/SipHash.h` | `src/Common/SipHash.h` | 内嵌独立 SipHash 实现 |
| `src/IO/ReadBuffer.h` / `WriteBuffer.h` | `src/IO/Buffer.h` | 简化读写 buffer 抽象 |
| `src/IO/ReadHelpers.h` / `WriteHelpers.h` | `src/IO/Helpers.h` | 仅实现移植所需读写辅助函数 |
| `src/Common/assert_cast.h` / `typeid_cast.h` | `src/Common/Cast.h` | 简化类型转换辅助 |
| `base/*` 基础类型 | `src/base/types.h` / `defines.h` | 提取 `UInt8/Int8/...`、宏定义 |

> 第三方库（boost、Poco、fmt、ICU、lz4 等）在本次移植中**不引入**，通过简化实现绕过。

### 阶段 2：核心模块移植

按依赖顺序分批移植：

#### 2.1 Type 系统

第一批最底层、依赖最少的文件：

- `src/Core/Types.h`
- `src/Core/Types_fwd.h`
- `src/Core/TypeId.h`
- `src/Core/callOnTypeIndex.h`
- `src/Core/Field.h` / `.cpp`
- `src/Core/CompareHelper.h`
- `src/Core/Names.h`
- `src/Core/Defines.h`

#### 2.2 DataType 系统

第二批，依赖 Type 系统和简单基础设施：

- `src/DataTypes/IDataType.h` / `.cpp`
- `src/DataTypes/IDataType_fwd.h`
- 标量类型：`DataTypeNumberBase`、`DataTypesNumber`、`DataTypeString`、`DataTypeFixedString`
- 时间类型：`DataTypeDate`、`DataTypeDate32`、`DataTypeDateTime`
- 复合类型：`DataTypeArray`、`DataTypeTuple`、`DataTypeNullable`
- 其他：`DataTypeEnum`、`DataTypeUUID`、`DataTypeNothing`

#### 2.3 Serialization 层

第三批，为 DataType 的文本/二进制序列化提供接口：

- `src/DataTypes/Serializations/ISerialization.h` / `.cpp`
- `SerializationNumber`、`SerializationString`、`SerializationFixedString`
- `SerializationDate`、`SerializationDate32`
- `SerializationArray`、`SerializationTuple`、`SerializationNullable`

#### 2.4 Column 系统

第四批，依赖 DataType 的 `createColumn()`：

- `src/Columns/IColumn.h` / `.cpp`
- `src/Columns/IColumn_fwd.h`、`IColumnImpl.h`
- `ColumnVector`、`ColumnDecimal`、`ColumnString`、`ColumnFixedString`
- `ColumnArray`、`ColumnTuple`、`ColumnNullable`、`ColumnConst`
- `ColumnsCommon`、`ColumnsNumber`、`ColumnFixedSizeHelper`

### 阶段 3：验证与扩展

- 使用 `gtest` 或最小 `main()` 测试：
  - 创建 `DataTypeInt32`、`DataTypeString`、`DataTypeArray` 等
  - 通过 `createColumn()` 创建对应 Column
  - 插入/读取数据、序列化/反序列化
- 逐步扩展：Decimal、Enum、LowCardinality、Map 等。

---

## 三、移植原则

1. **最小可用**：第一轮只保留 `Int/Float/String/Date/Decimal/Enum/Array/Tuple/Nullable` 及其 Column。
2. **依赖剥离**：任何来自 `src/Parsers`、`src/Interpreters`、`src/AggregateFunctions`、`src/Functions`、`src/Processors`、`src/Storages`、`src/Compression` 的头文件都要移除或替换。
3. **不引第三方库**：不使用 boost、Poco、fmt、ICU、lz4 等；需要时自行实现最小等价功能。
4. **保留命名空间**：统一放到 `DB` 命名空间，便于后续与 ClickHouse 生态对齐。
5. **版本受控**：每批移植后通过编译与最小测试，再进入下一批。

---

## 四、目录结构设计（VortexDB）

```text
/home/andy/VortexDB/
├── docs/porting/
│   ├── roadmap.md                # 本文件
│   ├── file_manifest.md          # 移植文件清单
│   └── dependency_removal.md     # 需要移除/替换的依赖清单
├── scripts/porting/              # 自动化剥离/检查脚本（后续补充）
├── src/
│   ├── base/                     # 基础类型与宏（从 ClickHouse base/ 提取）
│   │   ├── types.h
│   │   ├── defines.h
│   │   ├── Decimal.h
│   │   └── ...
│   ├── Common/                   # 基础设施替换
│   │   ├── COW.h
│   │   ├── PODArray.h
│   │   ├── Exception.h
│   │   ├── SipHash.h
│   │   ├── Cast.h
│   │   └── ...
│   ├── IO/                       # IO 抽象替换
│   │   ├── Buffer.h
│   │   └── Helpers.h
│   ├── Core/                     # Type / Field / Block
│   │   ├── Types.h
│   │   ├── TypeId.h
│   │   ├── Field.h/.cpp
│   │   └── ...
│   ├── DataTypes/                # DataType 系统
│   │   ├── IDataType.h/.cpp
│   │   ├── DataTypeNumberBase.h/.cpp
│   │   ├── DataTypesNumber.h/.cpp
│   │   ├── DataTypeString.h/.cpp
│   │   ├── Serializations/
│   │   │   ├── ISerialization.h/.cpp
│   │   │   └── ...
│   │   └── ...
│   └── Columns/                  # Column 系统
│       ├── IColumn.h/.cpp
│       ├── ColumnVector.h/.cpp
│       ├── ColumnString.h/.cpp
│       └── ...
└── tests/                        # 单元测试
    └── ...
```

---

## 五、风险与注意事项

| 风险 | 应对措施 |
|------|----------|
| `Field` 使用内存追踪分配器 | 替换为 `std::vector` 或自定义分配器 |
| `PODArray` 涉及 SIMD padding 与 mmap | 第一轮用简化版 `std::vector` 封装 |
| `DataTypeFactory` 依赖 SQL Parser | 本轮不移植，手动构造 DataType |
| `IDataType::serializeText` 依赖 FormatSettings | 提供简化版 `FormatSettings` 结构体 |
| 宽整数（Int128/256）依赖 boost | 第一轮可仅支持 Int64/UInt64，后续补充 |

---

## 六、下一步行动

1. 评审并确认 `docs/porting/file_manifest.md` 与 `docs/porting/dependency_removal.md`。
2. 创建 `src/base/`、`src/Common/`、`src/IO/` 的简化基础设施。
3. 按阶段 2 顺序开始第一批文件移植。
