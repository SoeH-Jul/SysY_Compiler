#!/bin/bash

TEST_DIR="/Users/sinc/Desktop/NKU-Compiler2025-main/testcase/functional/Basic"
COMPILER="./bin/compiler"
LOG="typecheck_test.log"

echo "=== SysY Parser + TypeCheck Batch Test ===" > $LOG

pass=0
fail=0

# 自然排序（1,2,3,...100）
for sy in $(ls "$TEST_DIR"/*.sy | sort -V); do
    base=$(basename "$sy" .sy)
    echo -n "Checking $base ... "

    # 仅调用 parser（包含类型检查）
    output=$($COMPILER -llvm "$sy" 2>&1 | grep -i "error")

    # 判断是否有 error
    if echo "$output" | grep -qi "error"; then
        echo -e "\033[31mFAIL\033[0m"
        echo "[FAIL] $base" >> $LOG
        echo "$output" >> $LOG
        echo "--------" >> $LOG
        ((fail++))
    else
        echo -e "\033[32mPASS\033[0m"
        echo "[PASS] $base" >> $LOG
        ((pass++))
    fi
done

echo "===============================" | tee -a $LOG
echo "Passed: $pass" | tee -a $LOG
echo "Failed: $fail" | tee -a $LOG
echo "Log saved to $LOG"

: <<'EOF'
这是一个多行注释

运行方式：
chmod +x basic_test.sh
./basic_test.sh

EOF