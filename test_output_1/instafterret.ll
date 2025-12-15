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
	%reg_3 = add i32 114509, 0
	%reg_4 = add i32 5, %reg_3
	call void @putint(i32 %reg_4)
	%reg_5 = add i32 10, 0
	call void @putch(i32 %reg_5)
	%reg_6 = add i32 0, 0
	ret i32 %reg_6
}
