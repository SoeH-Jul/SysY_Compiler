bin/compiler -llvm -o dz.ll testcase/semant/div_zero2.sy 2> dz.err
bin/compiler -llvm -o iv.ll testcase/semant/invalid_expr3.sy 2> iv.err
bin/compiler -llvm -o md.ll testcase/semant/multi_def3.sy 2> md.err
bin/compiler -llvm -o ud.ll testcase/semant/undef4.sy 2> ud.err
bin/compiler -llvm -o uc.ll testcase/semant/unmatch_call3.sy 2> uc.err
