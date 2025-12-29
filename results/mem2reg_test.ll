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
	%reg_10 = sub i32 10, 10
	%reg_13 = add i32 %reg_10, 10
	%reg_15 = sub i32 %reg_13, 10
	br label %Block2
Block2:
	%reg_20 = add i32 10, 0
	%reg_22 = add i32 0, 0
	%reg_108 = add i32 1, 0
	br label %Block3
Block3:
	%reg_115 = phi i32 [ 0, %Block2 ], [ %reg_109, %Block8 ]
	%reg_126 = phi i32 [ 0, %Block2 ], [ %reg_116, %Block8 ]
	%reg_137 = phi i32 [ %reg_15, %Block2 ], [ %reg_136, %Block8 ]
	%reg_18 = icmp slt i32 %reg_115, 1000000
	br i1 %reg_18, label %Block4, label %Block5
Block4:
	%reg_21 = srem i32 %reg_115, %reg_20
	%reg_23 = icmp eq i32 %reg_21, %reg_22
	br i1 %reg_23, label %Block6, label %Block7
Block5:
	call void @putint(i32 %reg_126)
	%reg_111 = add i32 10, 0
	call void @putch(i32 %reg_111)
	call void @putint(i32 %reg_137)
	call void @putch(i32 %reg_111)
	%reg_114 = add i32 0, 0
	ret i32 %reg_114
Block6:
	br label %Block8
Block7:
	%reg_28 = add i32 1, 0
	%reg_29 = icmp eq i32 %reg_21, %reg_28
	br i1 %reg_29, label %Block9, label %Block10
Block8:
	%reg_116 = phi i32 [ %reg_126, %Block6 ], [ %reg_117, %Block11 ]
	%reg_136 = phi i32 [ %reg_137, %Block6 ], [ %reg_135, %Block11 ]
	%reg_109 = add i32 %reg_115, %reg_108
	br label %Block3
Block9:
	%reg_31 = add i32 2, 0
	%reg_32 = add i32 %reg_126, %reg_31
	br label %Block11
Block10:
	%reg_36 = add i32 2, 0
	%reg_37 = icmp eq i32 %reg_21, %reg_36
	br i1 %reg_37, label %Block12, label %Block13
Block11:
	%reg_117 = phi i32 [ %reg_32, %Block9 ], [ %reg_118, %Block14 ]
	%reg_135 = phi i32 [ %reg_137, %Block9 ], [ %reg_134, %Block14 ]
	br label %Block8
Block12:
	%reg_39 = add i32 3, 0
	%reg_40 = add i32 %reg_126, %reg_39
	br label %Block14
Block13:
	%reg_44 = add i32 3, 0
	%reg_45 = icmp eq i32 %reg_21, %reg_44
	br i1 %reg_45, label %Block15, label %Block16
Block14:
	%reg_118 = phi i32 [ %reg_40, %Block12 ], [ %reg_119, %Block17 ]
	%reg_134 = phi i32 [ %reg_137, %Block12 ], [ %reg_133, %Block17 ]
	br label %Block11
Block15:
	%reg_47 = add i32 4, 0
	%reg_48 = add i32 %reg_126, %reg_47
	br label %Block17
Block16:
	%reg_52 = add i32 4, 0
	%reg_53 = icmp eq i32 %reg_21, %reg_52
	br i1 %reg_53, label %Block18, label %Block19
Block17:
	%reg_119 = phi i32 [ %reg_48, %Block15 ], [ %reg_120, %Block20 ]
	%reg_133 = phi i32 [ %reg_137, %Block15 ], [ %reg_132, %Block20 ]
	br label %Block14
Block18:
	%reg_55 = add i32 5, 0
	%reg_56 = add i32 %reg_126, %reg_55
	br label %Block20
Block19:
	%reg_60 = add i32 5, 0
	%reg_61 = icmp eq i32 %reg_21, %reg_60
	br i1 %reg_61, label %Block21, label %Block22
Block20:
	%reg_120 = phi i32 [ %reg_56, %Block18 ], [ %reg_121, %Block23 ]
	%reg_132 = phi i32 [ %reg_137, %Block18 ], [ %reg_131, %Block23 ]
	br label %Block17
Block21:
	%reg_63 = add i32 6, 0
	%reg_64 = add i32 %reg_126, %reg_63
	br label %Block23
Block22:
	%reg_68 = add i32 6, 0
	%reg_69 = icmp eq i32 %reg_21, %reg_68
	br i1 %reg_69, label %Block24, label %Block25
Block23:
	%reg_121 = phi i32 [ %reg_64, %Block21 ], [ %reg_122, %Block26 ]
	%reg_131 = phi i32 [ %reg_137, %Block21 ], [ %reg_127, %Block26 ]
	br label %Block20
Block24:
	%reg_71 = add i32 7, 0
	%reg_72 = add i32 %reg_126, %reg_71
	br label %Block26
Block25:
	%reg_77 = add i32 7, 0
	%reg_78 = icmp eq i32 %reg_21, %reg_77
	br i1 %reg_78, label %Block27, label %Block28
Block26:
	%reg_122 = phi i32 [ %reg_72, %Block24 ], [ %reg_123, %Block29 ]
	%reg_127 = phi i32 [ %reg_72, %Block24 ], [ %reg_128, %Block29 ]
	br label %Block23
Block27:
	%reg_80 = add i32 8, 0
	%reg_81 = add i32 %reg_126, %reg_80
	%reg_84 = add i32 %reg_137, %reg_44
	br label %Block29
Block28:
	%reg_88 = add i32 8, 0
	%reg_89 = icmp eq i32 %reg_21, %reg_88
	br i1 %reg_89, label %Block30, label %Block31
Block29:
	%reg_123 = phi i32 [ %reg_81, %Block27 ], [ %reg_124, %Block32 ]
	%reg_128 = phi i32 [ %reg_84, %Block27 ], [ %reg_129, %Block32 ]
	br label %Block26
Block30:
	%reg_91 = add i32 9, 0
	%reg_92 = add i32 %reg_126, %reg_91
	%reg_95 = add i32 %reg_137, %reg_52
	br label %Block32
Block31:
	%reg_99 = add i32 9, 0
	%reg_100 = icmp eq i32 %reg_21, %reg_99
	br i1 %reg_100, label %Block33, label %Block34
Block32:
	%reg_124 = phi i32 [ %reg_92, %Block30 ], [ %reg_125, %Block34 ]
	%reg_129 = phi i32 [ %reg_95, %Block30 ], [ %reg_130, %Block34 ]
	br label %Block29
Block33:
	%reg_103 = add i32 %reg_126, %reg_20
	%reg_105 = add i32 11, 0
	%reg_106 = add i32 %reg_137, %reg_105
	br label %Block34
Block34:
	%reg_125 = phi i32 [ %reg_126, %Block31 ], [ %reg_103, %Block33 ]
	%reg_130 = phi i32 [ %reg_137, %Block31 ], [ %reg_106, %Block33 ]
	br label %Block32
}
