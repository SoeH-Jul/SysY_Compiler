import argparse
import subprocess
import os

def execute(command):
    return subprocess.run(command, capture_output=True, text=True)

def execute_with_stdin_out(command):
    return os.system(command)%255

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
    
    result = execute(["clang",output,"-c","-o","tmp.o","-w"])
    if(result.returncode != 0):
        print("\033[93mOutPut Error on \033[0m"+input)
        return 0
        
    result = execute(["clang","tmp.o","lib/libsysy_mac.a"])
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

def print_optimize_status(file_name, passed):
    if passed:
        print("\033[92mOptimize Test Passed on \033[0m"+file_name)
    else:
        print("\033[91mOptimize Test Failed on \033[0m"+file_name)


def check_eli_unreachablebb(output_folder, case_name, file_name):
    result_ll = case_name + ".ll"
    ll_path   = os.path.join(output_folder, result_ll)
    try:
        stats = os.stat(ll_path)
    except OSError:
        print("\033[91mUnknown Error on \033[0m"+ll_path+", \033[91mPlease check your output file\033[0m")
        print_optimize_status(file_name, False)
        return

    if stats.st_size > 8000:
        print_optimize_status(file_name, False)
    else:
        print_optimize_status(file_name, True)


def check_basic_mem2reg(output_folder, case_name, file_name):
    result_ll = case_name + ".ll"
    ll_path   = os.path.join(output_folder, result_ll)
    try:
        with open(ll_path) as res:
            resfile = res.readlines()
    except Exception as e:
        print("\033[91mUnknown Error on \033[0m"+ll_path+", \033[91mPlease check your output file\033[0m")
        print_optimize_status(file_name, False)
        return

    for line in resfile:
        if "alloca" in line:
            print_optimize_status(file_name, False)
            break
    else:
        print_optimize_status(file_name, True)


def default_check(_, __, file_name):
    print_optimize_status(file_name, True)


FOLDER_CHECKERS = {
    "eliUnreachablebb": check_eli_unreachablebb,
    "basic_mem2reg": check_basic_mem2reg,
}

input_folders = [
    "basic_mem2reg",
    "mem2reg",
    "eliUnreachablebb",
    "adce",
    "scalar_cse",
    "scalar_licm",
    "sccp",
]
output_folder = "test_output_1"
opt_arg = "-O1"

for input_name in input_folders: 
    input_folder = "testcase/optimize/" + input_name   
    for file in os.listdir(input_folder):
        if(file.endswith(".sy")):
            name = file.split(".")[0]
            input = name+".in"
            output = name+".out"
            if(os.path.exists(input_folder + '/' + name + ".in")):
                result_flag = execute_ir(
                    input_folder+'/'+file,
                    output_folder+'/'+name+".ll",
                    opt_arg,
                    input_folder+'/'+input,
                    input_folder+'/'+output,
                    "tmp.out",
                )
            else:
                result_flag = execute_ir(
                    input_folder+'/'+file,
                    output_folder+'/'+name+".ll",
                    opt_arg,
                    "none",
                    input_folder+'/'+output,
                    "tmp.out",
                )

            if not result_flag:
                print_optimize_status(file, False)
                continue

            checker = FOLDER_CHECKERS.get(input_name, default_check)
            checker(output_folder, name, file)

os.system("rm tmp.out")
os.system("rm a.out")
