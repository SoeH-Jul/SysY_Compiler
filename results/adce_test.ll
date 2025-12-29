; Function Declarations
declare i32 @getint()
declare i32 @getch()
declare i32 @getarray(ptr)
declare float @getfloat()
declare i32 @getfarray(ptr)
declare void @putint(i32)
declare void @putch(i32)
declare void @putarray(i32, ptr)
declare void @putfloat(float)
declare void @putfarray(i32, ptr)
declare void @_sysy_starttime(i32)
declare void @_sysy_stoptime(i32)
declare void @llvm.memset.p0.i32(ptr, i8, i32, i1)

; Global Variable Declarations
@g = global i32 63

; Function Definitions
define i32 @add(i32 %reg_1, i32 %reg_2)
{
Block0:
	br label %Block1
Block1:
	%reg_7 = add i32 %reg_1, %reg_2
	ret i32 %reg_7
}

define i32 @sadd(i32 %reg_1, i32 %reg_2)
{
Block0:
	br label %Block1
Block1:
	%reg_5 = add i32 80, 0
	store i32 %reg_5, ptr @g
	%reg_8 = add i32 %reg_1, %reg_2
	ret i32 %reg_8
}

define i32 @main()
{
Block0:
	br label %Block1
Block1:
	%reg_2 = call i32 @getint()
	%reg_4 = call i32 @getint()
	br label %Block2
Block2:
	%reg_34 = add i32 4, 0
	%reg_38 = add i32 10, 0
	%reg_42 = add i32 998244353, 0
	%reg_45 = add i32 1, 0
	%reg_1065 = add i32 2, 0
	%reg_1127 = add i32 0, 0
	br label %Block3
Block3:
	%reg_1292 = phi i32 [ 0, %Block2 ], [ %reg_43, %Block7 ]
	%reg_1293 = phi i32 [ 0, %Block2 ], [ %reg_1263, %Block7 ]
	%reg_29 = icmp slt i32 %reg_1293, %reg_4
	br i1 %reg_29, label %Block4, label %Block5
Block4:
	%reg_32 = add i32 %reg_1292, %reg_1293
	%reg_35 = sdiv i32 %reg_1293, %reg_34
	%reg_36 = add i32 %reg_32, %reg_35
	%reg_39 = sdiv i32 %reg_1293, %reg_38
	%reg_40 = add i32 %reg_36, %reg_39
	%reg_43 = srem i32 %reg_40, %reg_42
	%reg_1126 = srem i32 %reg_1293, %reg_1065
	%reg_1128 = icmp eq i32 %reg_1126, %reg_1127
	br i1 %reg_1128, label %Block6, label %Block7
Block5:
	call void @putint(i32 %reg_1292)
	%reg_1280 = add i32 10, 0
	call void @putch(i32 %reg_1280)
	%reg_1282 = add i32 1, 0
	%reg_1283 = add i32 2, 0
	%reg_1284 = call i32 @add(i32 %reg_1282, i32 %reg_1283)
	%reg_1286 = add i32 3, 0
	%reg_1287 = add i32 4, 0
	%reg_1288 = call i32 @sadd(i32 %reg_1286, i32 %reg_1287)
	%reg_1289 = load i32, ptr @g
	call void @putch(i32 %reg_1289)
	call void @putch(i32 %reg_1280)
	%reg_1291 = add i32 0, 0
	ret i32 %reg_1291
Block6:
	br label %Block7
Block7:
	%reg_1263 = add i32 %reg_1293, %reg_45
	br label %Block3
}
