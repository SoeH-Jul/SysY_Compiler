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


; Function Definitions
define i32 @main()
{
Block0:
	br label %Block1
Block1:
	br label %Block2
Block2:
	br label %Block3
Block3:
	%reg_918 = phi i32 [ 0, %Block2 ], [ %reg_20, %Block7 ]
	%reg_5 = icmp slt i32 %reg_918, 100000
	br i1 %reg_5, label %Block4, label %Block5
Block4:
	%reg_7 = add i32 9961, 0
	%reg_8 = icmp sgt i32 %reg_918, %reg_7
	br i1 %reg_8, label %Block6, label %Block7
Block5:
	%reg_22 = add i32 5000, 0
	%reg_23 = icmp sgt i32 %reg_918, %reg_22
	br i1 %reg_23, label %Block13, label %Block14
Block6:
	br label %Block8
Block7:
	%reg_19 = add i32 1, 0
	%reg_20 = add i32 %reg_918, %reg_19
	br label %Block3
Block8:
	br label %Block9
Block9:
	%reg_11 = icmp slt i32 %reg_918, 100000
	br i1 %reg_11, label %Block10, label %Block11
Block10:
	call void @putint(i32 %reg_918)
	%reg_13 = add i32 10, 0
	call void @putch(i32 %reg_13)
	%reg_14 = add i32 0, 0
	br label %Block578
Block11:
	br label %Block7
Block13:
	%reg_24 = add i32 0, 0
	br label %Block578
Block14:
	%reg_917 = add i32 0, 0
	br label %Block578
Block578:
	%reg_919 = phi i32 [ %reg_14, %Block10 ], [ %reg_24, %Block13 ], [ %reg_917, %Block14 ]
	ret i32 %reg_919
}
