import argparse
import subprocess
import os
import re

def execute(command):
    return subprocess.run(command, capture_output=True, text=True)

def execute_with_stdin_out(command):
    return os.system(command)%255

def compile_ir_only(source, output, opt_level):
    result = execute(["timeout","10","./bin/compiler","-llvm","-o",output,opt_level,source])
    if result.returncode != 0:
        print(f"\033[93mBaseline IR generation failed for \033[0m{source} \033[93m(opt {opt_level})\033[0m")
        return False
    return True

def read_text_file(path):
    try:
        with open(path, "r") as f:
            return f.read()
    except Exception as e:
        print(f"\033[91mUnknown Error on \033[0m{path}: {e}\033[0m")
        return None

def estimate_ir_instruction_count(ir_text):
    count = 0
    in_function = False
    for raw_line in ir_text.splitlines():
        line = raw_line.strip()
        if line.startswith("define "):
            in_function = True
            continue
        if in_function and line == "}":
            in_function = False
            continue
        if not in_function:
            continue
        if not line or line.startswith(";") or line.endswith(":"):
            continue
        count += 1
    return count

ARITH_PREFIXES = (
    "add ",
    "sub ",
    "mul ",
    "sdiv ",
    "udiv ",
    "srem ",
    "urem ",
    "ashr ",
    "lshr ",
    "shl ",
    "fadd ",
    "fsub ",
    "fmul ",
    "fdiv ",
    "icmp ",
    "fcmp ",
)

def expression_duplicate_score(ir_text):
    expr_counts = {}
    for raw_line in ir_text.splitlines():
        line = raw_line.strip()
        if not line or line.startswith(";") or "=" not in line:
            continue
        rhs = line.split("=", 1)[1].strip()
        if any(rhs.startswith(prefix) for prefix in ARITH_PREFIXES):
            expr_counts[rhs] = expr_counts.get(rhs, 0) + 1
    duplicate_total = sum(count - 1 for count in expr_counts.values() if count > 1)
    max_repetition = max(expr_counts.values()) if expr_counts else 0
    return duplicate_total, max_repetition

def parse_ir_blocks(ir_text):
    blocks = {}
    current = None
    body_lines = []
    for raw_line in ir_text.splitlines():
        line = raw_line.strip()
        if line.endswith(":") and not line.startswith(";"):
            if current is not None:
                blocks[current] = "\n".join(body_lines)
            current = line[:-1]
            body_lines = []
        else:
            if current is not None:
                body_lines.append(raw_line)
    if current is not None:
        blocks[current] = "\n".join(body_lines)
    return blocks

def find_loop_body_label(blocks):
    for header, block_body in blocks.items():
        for raw_line in block_body.splitlines():
            line = raw_line.strip()
            match = re.match(r"br i1 .*label %([\w\.\-]+), label %([\w\.\-]+)", line)
            if match:
                body_label = match.group(1)
                if body_label not in blocks:
                    continue
                backedge_exists = any(f"br label %{header}" in other_block for other_block in blocks.values())
                if backedge_exists:
                    return body_label
    return None

def check_file(file1,file2):
    try:
        result = execute(["diff","--strip-trailing-cr",file1,file2,"-b"])
    except Exception as e:
        print("\033[91mUnknown Error on \033[0m"+file1+", \033[91mPlease check your output file\033[0m")
        return 1
    else:
        # print(result)
        return result.returncode

def add_returncode(file,ret):
    need_newline = False
    with open(file, "r") as f:
        try:
            content = f.read()
        except Exception as e:
            print("\033[91mUnknown Error on \033[0m"+file+", \033[91mPlease check your output file\033[0m")
            return False
        else:
            if len(content) > 0:
                if not content.endswith("\n"):
                    need_newline = True

    with open(file, "a+") as f:
        if need_newline:
            f.write("\n")
        f.write(str(ret))
        f.write("\n")
    return False

# 测试用例的返回值的不要为124或139，否则会导致测试程序误判

def execute_ir(input,output,opt,stdin,stdout,testout):
    result = execute(["timeout","10","./bin/compiler","-llvm","-o",output,opt,input])
    if(result.returncode != 0):
        print("\033[93mCompile Error on \033[0m"+input)
        return 0
    
    result = execute(["timeout","10","clang",output,"-c","-o","tmp.o","-w"])
    if(result.returncode != 0):
        print("\033[93mOutPut Error on \033[0m"+input)
        return 0
        
    result = execute(["timeout","10","clang","tmp.o","lib/libsysy_mac.a"])
    if(result.returncode != 0):
        result = execute(["rm","-rf","tmp.o"])
        print("\033[93mLink Error on \033[0m"+input)
        return 0
    
    execute(["rm","-rf","tmp.o"])
    result = 0
    if(stdin=="none"):
        result = execute_with_stdin_out("timeout 1 ./a.out > "+testout + " 2>/dev/null")
    else:
        result = execute_with_stdin_out("timeout 1 ./a.out < "+stdin+" > "+testout + " 2>/dev/null")
    if(result == 124):
        print("\033[93mTime Limit Execced on \033[0m"+input)
        return 0
    elif(result == 139):
        print("\033[95mRunTime Error on \033[0m"+input)
        return 0
    
    add_returncode(testout,result)
    
    if(check_file(testout,stdout)==0):
        print("\033[92mCorrect Answer on \033[0m"+input)
        return 1
    else:
        print("\033[91mWrong Answer on \033[0m"+input)
        return 0

input_folders = ["basic_mem2reg","mem2reg","eliUnreachablebb","adce","scalar_cse","scalar_licm","tco"]
output_folder = "test_output"
opt_arg = "-O1"
os.makedirs(output_folder, exist_ok=True)

for input_name in input_folders: 
    input_folder = "testcase/optimize/" + input_name   
    for file in os.listdir(input_folder):
        if(file.endswith(".sy")):
            name = file.split(".")[0]
            source_path = input_folder + '/' + file
            input = name+".in"
            output = name+".out"
            if(os.path.exists(input_folder + '/' + name + ".in")):
                execute_ir(source_path, output_folder+'/'+name+".ll", opt_arg, input_folder+'/'+input, input_folder+'/'+output, "tmp.out")
            else:
                execute_ir(source_path, output_folder+'/'+name+".ll", opt_arg, "none", input_folder+'/'+output, "tmp.out")
            
            # 检查优化效果
            if(input_name=="eliUnreachablebb"):
                result_ll = name + ".ll"
                if os.path.exists(output_folder+"/"+result_ll):
                    stats = os.stat(output_folder+"/"+result_ll)
                    if(stats.st_size > 8000):
                        print("\033[91mOptimize Test Failed on \033[0m"+file)    
                    else:
                        print("\033[92mOptimize Test Passed on \033[0m"+file)
                        
            if(input_name=="basic_mem2reg"):
                result_ll = name + ".ll"
                if os.path.exists(output_folder+"/"+result_ll):
                    is_alloca=0
                    with open(output_folder+"/"+result_ll) as res:
                        try:
                            resfile = res.readlines()
                        except Exception as e:
                            print("\033[91mUnknown Error on \033[0m"+result_ll+", \033[91mPlease check your output file\033[0m")
                        else:
                            for line in resfile:
                                if "alloca" in line:
                                    print("\033[91mOptimize Test Failed on \033[0m"+file)
                                    is_alloca=1
                                    break  
                            if(is_alloca==0):
                                print("\033[92mOptimize Test Passed on \033[0m"+file)
            
            if(input_name=="mem2reg"):
                result_ll = name + ".ll"
                if os.path.exists(output_folder+"/"+result_ll):
                    # 完整mem2reg应该：
                    # 1. 插入phi指令（跨基本块的变量）
                    # 2. 消除alloca指令（变量提升到寄存器）
                    # 3. 完成变量重命名（SSA形式）
                    has_phi = False
                    has_alloca = False
                    phi_count = 0
                    with open(output_folder+"/"+result_ll) as res:
                        try:
                            content = res.read()
                            lines = content.split('\n')
                        
                            for line in lines:
                                # 检查是否有phi指令（说明支配树和phi插入成功）
                                if ' phi ' in line and '=' in line:
                                    has_phi = True
                                    phi_count += 1
                                # 检查是否还有alloca（应该被消除）
                                if 'alloca' in line and not line.strip().startswith(';'):
                                    has_alloca = True
                        
                            # 完整mem2reg的验证标准：
                            # - 应该有phi指令（证明跨基本块变量提升成功）
                            # - 不应该有alloca（证明内存到寄存器转换完成）
                            if name == "complex_phi":
                                if has_phi and not has_alloca:
                                    print(f"\033[92mOptimize Test Passed on \033[0m{file} \033[92m(phi nodes inserted: {phi_count})\033[0m")
                                elif not has_phi:
                                    print(f"\033[91mOptimize Test Failed on \033[0m{file} \033[91m(phi nodes missing)\033[0m")
                                else:
                                    print(f"\033[91mOptimize Test Failed on \033[0m{file} \033[91m(unexpected alloca)\033[0m")
                            else:
                                if has_phi and not has_alloca:
                                    print(f"\033[92mOptimize Test Passed on \033[0m{file} \033[92m(phi nodes: {phi_count}, alloca eliminated)\033[0m")
                                elif not has_alloca and not has_phi:
                                    # 可能是简单情况，没有跨基本块变量
                                    print(f"\033[92mOptimize Test Passed on \033[0m{file} \033[93m(no phi needed, alloca eliminated)\033[0m")
                                elif has_alloca:
                                    print(f"\033[91mOptimize Test Failed on \033[0m{file} \033[91m(alloca not eliminated)\033[0m")
                                else:
                                    print(f"\033[93mOptimize Test Warning on \033[0m{file} \033[93m(has phi but check alloca manually)\033[0m")
                        except Exception as e:
                            print(f"\033[91mUnknown Error on \033[0m{result_ll}: {e}")
                                
            if(input_name=="adce"):
                result_ll = name + ".ll"
                output_path = os.path.join(output_folder, result_ll)
                if os.path.exists(output_path):
                    opt_text = read_text_file(output_path)
                    if opt_text is None:
                        continue
                    baseline_path = os.path.join(output_folder, f"{name}_O0.ll")
                    baseline_text = None
                    if compile_ir_only(source_path, baseline_path, "-O0"):
                        baseline_text = read_text_file(baseline_path)
                    if os.path.exists(baseline_path):
                        os.remove(baseline_path)
                    if baseline_text is None:
                        print("\033[93mOptimize Test Warning on \033[0m"+file+" \033[93m(baseline unavailable)\033[0m")
                        continue
                    base_inst = estimate_ir_instruction_count(baseline_text)
                    opt_inst = estimate_ir_instruction_count(opt_text)
                    if opt_inst < base_inst:
                        print("\033[92mOptimize Test Passed on \033[0m"+file+f" \033[92m(instr {opt_inst} < {base_inst})\033[0m")
                    else:
                        print("\033[91mOptimize Test Failed on \033[0m"+file+f" \033[91m(instr {opt_inst} >= {base_inst})\033[0m")
            
            if(input_name=="scalar_cse"):
                result_ll = name + ".ll"
                output_path = os.path.join(output_folder, result_ll)
                if os.path.exists(output_path):
                    opt_text = read_text_file(output_path)
                    if opt_text is None:
                        continue
                    baseline_path = os.path.join(output_folder, f"{name}_O0.ll")
                    baseline_text = None
                    if compile_ir_only(source_path, baseline_path, "-O0"):
                        baseline_text = read_text_file(baseline_path)
                    if os.path.exists(baseline_path):
                        os.remove(baseline_path)
                    if baseline_text is None:
                        print("\033[93mOptimize Test Warning on \033[0m"+file+" \033[93m(baseline unavailable)\033[0m")
                        continue
                    if name == "cse_mem_call":
                        base_loads = baseline_text.count("load i32, ptr @g")
                        opt_loads = opt_text.count("load i32, ptr @g")
                        if base_loads == 0:
                            print("\033[93mOptimize Test Warning on \033[0m"+file+" \033[93m(no target loads in baseline)\033[0m")
                        elif opt_loads < base_loads:
                            print("\033[92mOptimize Test Passed on \033[0m"+file+f" \033[92m(loads {opt_loads} < {base_loads})\033[0m")
                        else:
                            print("\033[91mOptimize Test Failed on \033[0m"+file+f" \033[91m(loads {opt_loads} >= {base_loads})\033[0m")
                        continue
                    if name == "fre_bb_mem_call":
                        base_loads = baseline_text.count("load i32, ptr @g")
                        opt_loads = opt_text.count("load i32, ptr @g")
                        base_calls = baseline_text.count("call i32 @pure_id")
                        opt_calls = opt_text.count("call i32 @pure_id")
                        if base_loads == 0 or base_calls == 0:
                            print("\033[93mOptimize Test Warning on \033[0m"+file+" \033[93m(missing target ops in baseline)\033[0m")
                        elif opt_loads < base_loads and opt_calls < base_calls:
                            print("\033[92mOptimize Test Passed on \033[0m"+file+f" \033[92m(loads {opt_loads} < {base_loads}, calls {opt_calls} < {base_calls})\033[0m")
                        else:
                            print("\033[91mOptimize Test Failed on \033[0m"+file+f" \033[91m(loads {opt_loads}/{base_loads}, calls {opt_calls}/{base_calls})\033[0m")
                        continue
                    base_dup_total, base_max = expression_duplicate_score(baseline_text)
                    opt_dup_total, opt_max = expression_duplicate_score(opt_text)
                    if base_dup_total == 0:
                        print("\033[93mOptimize Test Warning on \033[0m"+file+" \033[93m(no duplicate expressions in baseline)\033[0m")
                    elif opt_dup_total < base_dup_total:
                        print("\033[92mOptimize Test Passed on \033[0m"+file+f" \033[92m(duplicates {opt_dup_total} < {base_dup_total}, max repeat {opt_max})\033[0m")
                    else:
                        print("\033[91mOptimize Test Failed on \033[0m"+file+f" \033[91m(duplicates {opt_dup_total} >= {base_dup_total})\033[0m")
            
            if(input_name=="scalar_licm"):
                result_ll = name + ".ll"
                output_path = os.path.join(output_folder, result_ll)
                if os.path.exists(output_path):
                    content = read_text_file(output_path)
                    if content is None:
                        continue
                    blocks = parse_ir_blocks(content)
                    loop_body_label = find_loop_body_label(blocks)
                    if not loop_body_label:
                        print("\033[93mOptimize Test Warning on \033[0m"+file+" \033[93m(loop structure not detected)\033[0m")
                        continue
                    loop_body = blocks.get(loop_body_label, "")
                    if name == "licm_mem_call":
                        load_in_body = "load i32, ptr @base" in loop_body
                        call_in_body = "call i32 @pure_callee" in loop_body
                        if load_in_body or call_in_body:
                            print("\033[91mOptimize Test Failed on \033[0m"+file+" \033[91m(invariant load/call not hoisted)\033[0m")
                        else:
                            print("\033[92mOptimize Test Passed on \033[0m"+file+" \033[92m(load+call hoisted)\033[0m")
                    else:
                        heavy_ops = ("srem i32", "sdiv i32")
                        heavy_in_body = any(op in loop_body for op in heavy_ops)
                        heavy_anywhere = any(op in content for op in heavy_ops)
                        if heavy_anywhere and not heavy_in_body:
                            print("\033[92mOptimize Test Passed on \033[0m"+file+" \033[92m(invariants hoisted out of loop)\033[0m")
                        elif heavy_anywhere and heavy_in_body:
                            print("\033[91mOptimize Test Failed on \033[0m"+file+" \033[91m(invariants still inside loop)\033[0m")
                        else:
                            print("\033[93mOptimize Test Warning on \033[0m"+file+" \033[93m(no heavy ops found)\033[0m")
            
            if(input_name=="tco"):
                result_ll = name + ".ll"
                if os.path.exists(output_folder+"/"+result_ll):
                    try:
                        with open(output_folder+"/"+result_ll) as res:
                            content = res.read()
                            func_mark = f"define i32 @{name}"
                            func_pos = content.find(func_mark)
                            if func_pos == -1:
                                print("\033[93mOptimize Test Warning on \033[0m"+file)
                                continue
                            next_define = content.find("\ndefine", func_pos + len(func_mark))
                            if next_define == -1:
                                next_define = len(content)
                            func_body = content[func_pos:next_define]
                            pattern = f"call i32 @{name}"
                            if pattern in func_body:
                                print("\033[91mOptimize Test Failed on \033[0m"+file+" \033[91m(tail call not eliminated)\033[0m")
                            else:
                                print("\033[92mOptimize Test Passed on \033[0m"+file+" \033[92m(tail recursion optimized)\033[0m")
                    except Exception as e:
                        print("\033[91mUnknown Error on \033[0m"+result_ll)

if os.path.exists("tmp.out"):
    os.remove("tmp.out")
if os.path.exists("a.out"):
    os.remove("a.out")
