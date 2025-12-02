#!/bin/bash

# Semant类型检查测试脚本
# 这些测试用例应该被编译器检测出语义错误

TEST_DIR="/Users/sinc/Desktop/NKU-Compiler2025-main/testcase/semant"
COMPILER="./bin/compiler"
LOG="semant_test.log"

# 检查测试目录是否存在
if [ ! -d "$TEST_DIR" ]; then
    echo "错误: 测试目录不存在: $TEST_DIR"
    exit 1
fi

# 检查编译器是否存在
if [ ! -f "$COMPILER" ]; then
    echo "错误: 编译器不存在: $COMPILER"
    echo "请先编译项目: make"
    exit 1
fi

echo "=== SysY Semant TypeCheck Test ===" | tee $LOG
echo "测试目录: $TEST_DIR" | tee -a $LOG
echo "开始时间: $(date)" | tee -a $LOG
echo "" | tee -a $LOG

pass=0
fail=0
total=0

# 遍历所有.sy文件
for sy in $(ls "$TEST_DIR"/*.sy 2>/dev/null | sort -V); do
    base=$(basename "$sy" .sy)
    total=$((total + 1))
    echo -n "Testing $base ... "
    
    # 运行编译器并捕获错误输出
    output=$($COMPILER -llvm "$sy" 2>&1)
    error_output=$(echo "$output" | grep -i "error")
    
    # 对于semant测试，应该检测到错误才算通过
    if echo "$output" | grep -qi "error"; then
        echo -e "\033[32mPASS\033[0m (检测到错误)"
        echo "[PASS] $base - 正确检测到语义错误" >> $LOG
        echo "错误信息: $error_output" >> $LOG
        ((pass++))
    else
        echo -e "\033[31mFAIL\033[0m (未检测到错误)"
        echo "[FAIL] $base - 应该检测到语义错误但未检测到" >> $LOG
        echo "编译器输出:" >> $LOG
        echo "$output" >> $LOG
        ((fail++))
    fi
    echo "--------" >> $LOG
done

echo "" | tee -a $LOG
echo "===============================" | tee -a $LOG
echo "总计: $total" | tee -a $LOG
echo "通过: $pass" | tee -a $LOG
echo "失败: $fail" | tee -a $LOG
echo "结束时间: $(date)" | tee -a $LOG
echo "===============================" | tee -a $LOG

# 计算通过率
if [ $total -gt 0 ]; then
    pass_rate=$(echo "scale=2; $pass * 100 / $total" | bc)
    echo "通过率: ${pass_rate}%" | tee -a $LOG
fi

echo ""
echo "详细日志已保存到: $LOG"

# 返回退出码：如果有失败的测试则返回1，否则返回0
if [ $fail -gt 0 ]; then
    exit 1
else
    exit 0
fi

: <<'EOF'
这是一个多行注释

运行方式：
chmod +x semant_test.sh
./semant_test.sh

EOF