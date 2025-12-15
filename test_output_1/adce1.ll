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
	%reg_2 = call i32 @getint()
	br label %Block2
Block2:
	br label %Block3
Block3:
	%reg_28 = phi i32 [ 0, %Block2 ], [ %reg_14, %Block4 ]
	%reg_30 = phi i32 [ 0, %Block2 ], [ %reg_11, %Block4 ]
	%reg_8 = icmp slt i32 %reg_28, %reg_2
	br i1 %reg_8, label %Block4, label %Block5
Block4:
	%reg_11 = add i32 %reg_30, %reg_28
	%reg_13 = add i32 1, 0
	%reg_14 = add i32 %reg_28, %reg_13
	br label %Block3
Block5:
	%reg_15 = add i32 0, 0
	br label %Block6
Block6:
	br label %Block7
Block7:
	%reg_29 = phi i32 [ %reg_15, %Block6 ], [ %reg_24, %Block8 ]
	%reg_31 = phi i32 [ 0, %Block6 ], [ %reg_21, %Block8 ]
	%reg_17 = add i32 10, 0
	%reg_18 = icmp slt i32 %reg_29, %reg_17
	br i1 %reg_18, label %Block8, label %Block9
Block8:
	%reg_21 = add i32 %reg_31, %reg_29
	%reg_23 = add i32 1, 0
	%reg_24 = add i32 %reg_29, %reg_23
	br label %Block7
Block9:
	call void @putint(i32 %reg_31)
	%reg_26 = add i32 10, 0
	call void @putch(i32 %reg_26)
	%reg_27 = add i32 0, 0
	ret i32 %reg_27
}
