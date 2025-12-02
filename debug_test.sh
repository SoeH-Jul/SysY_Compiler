#!/bin/bash
# 用于调试单个测试用例的脚本
# 用法: ./debug_test.sh <测试文件路径> [优化级别，默认0]

if [ $# -lt 1 ]; then
    echo "用法: $0 <测试文件路径> [优化级别，默认0]"
    echo "示例: $0 testcase/functional/Basic/87_if.sy 0"
    exit 1
fi

TEST_FILE="$1"
OPT_LEVEL="${2:-0}"
BASE_NAME=$(basename "$TEST_FILE" .sy)
OUTPUT_DIR="test_output"
IR_FILE="$OUTPUT_DIR/${BASE_NAME}-O${OPT_LEVEL}.ll"

# 创建输出目录
mkdir -p "$OUTPUT_DIR"

echo "=========================================="
echo "调试测试用例: $TEST_FILE"
echo "优化级别: -O${OPT_LEVEL}"
echo "=========================================="
echo ""

# 步骤1: 编译到IR
echo "步骤1: 编译 SysY 到 IR..."
echo "命令: ./bin/compiler -llvm -o $IR_FILE -O${OPT_LEVEL} $TEST_FILE"
echo ""

# 尝试直接运行，如果失败则用 spike
if ./bin/compiler -llvm -o "$IR_FILE" -O${OPT_LEVEL} "$TEST_FILE" 2>&1; then
    COMPILE_EXIT=0
else
    COMPILE_EXIT=$?
    # 如果直接运行失败，尝试用 spike（适用于 RISC-V 编译的编译器）
    if command -v spike >/dev/null 2>&1; then
        echo "直接运行失败，尝试使用 spike..."
        spike pk ./bin/compiler -llvm -o "$IR_FILE" -O${OPT_LEVEL} "$TEST_FILE" 2>&1
        COMPILE_EXIT=$?
    fi
fi

if [ $COMPILE_EXIT -ne 0 ]; then
    echo ""
    echo "❌ 编译失败 (退出码: $COMPILE_EXIT)"
    echo "这是 Compiler Error 的原因"
    exit 1
fi

echo "✅ 编译成功"
echo ""

# 检查IR文件是否存在
if [ ! -f "$IR_FILE" ]; then
    echo "❌ IR文件未生成: $IR_FILE"
    exit 1
fi

# 步骤2: 检查IR语法
echo "步骤2: 检查 IR 语法..."
echo "命令: llvm-as $IR_FILE -o /dev/null"
echo ""

llvm-as "$IR_FILE" -o /dev/null 2>&1
SYNTAX_EXIT=$?

if [ $SYNTAX_EXIT -ne 0 ]; then
    echo ""
    echo "❌ IR语法错误 (退出码: $SYNTAX_EXIT)"
    echo "这是 LLVM-IR Syntax Error 的原因"
    echo ""
    echo "生成的IR文件内容:"
    echo "----------------------------------------"
    cat "$IR_FILE"
    echo "----------------------------------------"
    exit 1
fi

echo "✅ IR语法正确"
echo ""

# 步骤3: 编译IR到目标文件
echo "步骤3: 编译 IR 到目标文件..."
echo "命令: clang $IR_FILE -c -o tmp.o -w"
echo ""

clang "$IR_FILE" -c -o tmp.o -w 2>&1
CLANG_EXIT=$?

if [ $CLANG_EXIT -ne 0 ]; then
    echo ""
    echo "❌ IR编译失败 (退出码: $CLANG_EXIT)"
    echo "这是 IR->Obj Error 的原因"
    echo ""
    echo "生成的IR文件内容:"
    echo "----------------------------------------"
    cat "$IR_FILE"
    echo "----------------------------------------"
    rm -f tmp.o
    exit 1
fi

echo "✅ IR编译成功"
echo ""

# 步骤4: 链接
echo "步骤4: 链接目标文件..."
echo "命令: clang tmp.o -o tmp.bin -L./lib -lsysy_mac"
echo ""

clang tmp.o -o tmp.bin -L./lib -lsysy_mac 2>&1
LINK_EXIT=$?

if [ $LINK_EXIT -ne 0 ]; then
    echo ""
    echo "❌ 链接失败 (退出码: $LINK_EXIT)"
    echo "这是 Link Error 的原因"
    rm -f tmp.o
    exit 1
fi

echo "✅ 链接成功"
echo ""

# 步骤5: 运行（如果有输入文件）
IN_FILE="${TEST_FILE%.sy}.in"
if [ -f "$IN_FILE" ]; then
    echo "步骤5: 运行程序 (使用输入文件: $IN_FILE)..."
    echo "命令: ./tmp.bin < $IN_FILE"
    echo ""
    ./tmp.bin < "$IN_FILE"
else
    echo "步骤5: 运行程序..."
    echo "命令: ./tmp.bin"
    echo ""
    ./tmp.bin
fi

RUN_EXIT=$?
echo ""
echo "程序退出码: $RUN_EXIT"

# 清理
rm -f tmp.o tmp.bin

echo ""
echo "=========================================="
echo "✅ 所有步骤完成"
echo "IR文件保存在: $IR_FILE"
echo "=========================================="

