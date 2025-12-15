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
	%reg_11 = add i32 55, 35
	%reg_13 = icmp eq i32 %reg_11, 90
	br i1 %reg_13, label %Block2, label %Block3
Block2:
	%reg_16 = add i32 0, 9961
	br label %Block3
Block3:
	%reg_72 = phi i32 [ 0, %Block1 ], [ %reg_16, %Block2 ]
	%reg_19 = add i32 55, 35
	%reg_20 = add i32 10, 0
	%reg_21 = add i32 %reg_19, %reg_20
	%reg_23 = icmp eq i32 %reg_21, 100
	br i1 %reg_23, label %Block4, label %Block5
Block4:
	%reg_26 = add i32 55, 35
	%reg_28 = icmp eq i32 %reg_26, 90
	br i1 %reg_28, label %Block6, label %Block7
Block5:
	%reg_74 = phi i32 [ %reg_72, %Block3 ], [ %reg_36, %Block7 ]
	%reg_39 = add i32 55, 35
	%reg_41 = icmp eq i32 %reg_39, 100
	br i1 %reg_41, label %Block8, label %Block9
Block6:
	%reg_31 = add i32 3, 0
	%reg_32 = sdiv i32 9760, %reg_31
	%reg_33 = add i32 %reg_72, %reg_32
	br label %Block7
Block7:
	%reg_73 = phi i32 [ %reg_72, %Block4 ], [ %reg_33, %Block6 ]
	%reg_36 = add i32 %reg_73, 9760
	br label %Block5
Block8:
	%reg_45 = mul i32 9961, 9760
	%reg_46 = add i32 %reg_74, %reg_45
	br label %Block9
Block9:
	%reg_75 = phi i32 [ %reg_74, %Block5 ], [ %reg_46, %Block8 ]
	%reg_48 = add i32 114515, 0
	%reg_49 = icmp eq i32 114514, %reg_48
	br i1 %reg_49, label %Block10, label %Block11
Block10:
	%reg_51 = add i32 3, 0
	%reg_52 = add i32 %reg_75, %reg_51
	br label %Block11
Block11:
	%reg_76 = phi i32 [ %reg_75, %Block9 ], [ %reg_52, %Block10 ]
	%reg_54 = add i32 1, 0
	%reg_55 = sub i32 114514, %reg_54
	%reg_56 = add i32 114514, 0
	%reg_57 = icmp slt i32 %reg_55, %reg_56
	br i1 %reg_57, label %Block12, label %Block13
Block12:
	%reg_59 = add i32 14, 0
	%reg_60 = add i32 %reg_76, %reg_59
	br label %Block13
Block13:
	%reg_77 = phi i32 [ %reg_76, %Block11 ], [ %reg_60, %Block12 ]
	%reg_62 = add i32 3, 0
	%reg_63 = add i32 114514, %reg_62
	%reg_64 = add i32 1919810, 0
	%reg_65 = icmp slt i32 %reg_63, %reg_64
	br i1 %reg_65, label %Block14, label %Block15
Block14:
	%reg_67 = add i32 334, 0
	%reg_68 = add i32 %reg_77, %reg_67
	br label %Block15
Block15:
	%reg_78 = phi i32 [ %reg_77, %Block13 ], [ %reg_68, %Block14 ]
	call void @putint(i32 %reg_78)
	%reg_70 = add i32 10, 0
	call void @putch(i32 %reg_70)
	%reg_71 = add i32 0, 0
	ret i32 %reg_71
}
