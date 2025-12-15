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
	%reg_104 = phi i32 [ 0, %Block2 ], [ %reg_98, %Block8 ]
	%reg_115 = phi i32 [ 0, %Block2 ], [ %reg_105, %Block8 ]
	%reg_126 = phi i32 [ 0, %Block2 ], [ %reg_125, %Block8 ]
	%reg_7 = icmp slt i32 %reg_104, 1000000
	br i1 %reg_7, label %Block4, label %Block5
Block4:
	%reg_9 = add i32 10, 0
	%reg_10 = srem i32 %reg_104, %reg_9
	%reg_11 = add i32 0, 0
	%reg_12 = icmp eq i32 %reg_10, %reg_11
	br i1 %reg_12, label %Block6, label %Block7
Block5:
	call void @putint(i32 %reg_115)
	%reg_100 = add i32 10, 0
	call void @putch(i32 %reg_100)
	call void @putint(i32 %reg_126)
	%reg_102 = add i32 10, 0
	call void @putch(i32 %reg_102)
	%reg_103 = add i32 0, 0
	ret i32 %reg_103
Block6:
	br label %Block8
Block7:
	%reg_15 = add i32 10, 0
	%reg_16 = srem i32 %reg_104, %reg_15
	%reg_17 = add i32 1, 0
	%reg_18 = icmp eq i32 %reg_16, %reg_17
	br i1 %reg_18, label %Block9, label %Block10
Block8:
	%reg_105 = phi i32 [ %reg_115, %Block6 ], [ %reg_106, %Block11 ]
	%reg_125 = phi i32 [ %reg_126, %Block6 ], [ %reg_124, %Block11 ]
	%reg_97 = add i32 1, 0
	%reg_98 = add i32 %reg_104, %reg_97
	br label %Block3
Block9:
	%reg_20 = add i32 2, 0
	%reg_21 = add i32 %reg_115, %reg_20
	br label %Block11
Block10:
	%reg_23 = add i32 10, 0
	%reg_24 = srem i32 %reg_104, %reg_23
	%reg_25 = add i32 2, 0
	%reg_26 = icmp eq i32 %reg_24, %reg_25
	br i1 %reg_26, label %Block12, label %Block13
Block11:
	%reg_106 = phi i32 [ %reg_21, %Block9 ], [ %reg_107, %Block14 ]
	%reg_124 = phi i32 [ %reg_126, %Block9 ], [ %reg_123, %Block14 ]
	br label %Block8
Block12:
	%reg_28 = add i32 3, 0
	%reg_29 = add i32 %reg_115, %reg_28
	br label %Block14
Block13:
	%reg_31 = add i32 10, 0
	%reg_32 = srem i32 %reg_104, %reg_31
	%reg_33 = add i32 3, 0
	%reg_34 = icmp eq i32 %reg_32, %reg_33
	br i1 %reg_34, label %Block15, label %Block16
Block14:
	%reg_107 = phi i32 [ %reg_29, %Block12 ], [ %reg_108, %Block17 ]
	%reg_123 = phi i32 [ %reg_126, %Block12 ], [ %reg_122, %Block17 ]
	br label %Block11
Block15:
	%reg_36 = add i32 4, 0
	%reg_37 = add i32 %reg_115, %reg_36
	br label %Block17
Block16:
	%reg_39 = add i32 10, 0
	%reg_40 = srem i32 %reg_104, %reg_39
	%reg_41 = add i32 4, 0
	%reg_42 = icmp eq i32 %reg_40, %reg_41
	br i1 %reg_42, label %Block18, label %Block19
Block17:
	%reg_108 = phi i32 [ %reg_37, %Block15 ], [ %reg_109, %Block20 ]
	%reg_122 = phi i32 [ %reg_126, %Block15 ], [ %reg_121, %Block20 ]
	br label %Block14
Block18:
	%reg_44 = add i32 5, 0
	%reg_45 = add i32 %reg_115, %reg_44
	br label %Block20
Block19:
	%reg_47 = add i32 10, 0
	%reg_48 = srem i32 %reg_104, %reg_47
	%reg_49 = add i32 5, 0
	%reg_50 = icmp eq i32 %reg_48, %reg_49
	br i1 %reg_50, label %Block21, label %Block22
Block20:
	%reg_109 = phi i32 [ %reg_45, %Block18 ], [ %reg_110, %Block23 ]
	%reg_121 = phi i32 [ %reg_126, %Block18 ], [ %reg_120, %Block23 ]
	br label %Block17
Block21:
	%reg_52 = add i32 6, 0
	%reg_53 = add i32 %reg_115, %reg_52
	br label %Block23
Block22:
	%reg_55 = add i32 10, 0
	%reg_56 = srem i32 %reg_104, %reg_55
	%reg_57 = add i32 6, 0
	%reg_58 = icmp eq i32 %reg_56, %reg_57
	br i1 %reg_58, label %Block24, label %Block25
Block23:
	%reg_110 = phi i32 [ %reg_53, %Block21 ], [ %reg_111, %Block26 ]
	%reg_120 = phi i32 [ %reg_126, %Block21 ], [ %reg_116, %Block26 ]
	br label %Block20
Block24:
	%reg_60 = add i32 7, 0
	%reg_61 = add i32 %reg_115, %reg_60
	br label %Block26
Block25:
	%reg_64 = add i32 10, 0
	%reg_65 = srem i32 %reg_104, %reg_64
	%reg_66 = add i32 7, 0
	%reg_67 = icmp eq i32 %reg_65, %reg_66
	br i1 %reg_67, label %Block27, label %Block28
Block26:
	%reg_111 = phi i32 [ %reg_61, %Block24 ], [ %reg_112, %Block29 ]
	%reg_116 = phi i32 [ %reg_61, %Block24 ], [ %reg_117, %Block29 ]
	br label %Block23
Block27:
	%reg_69 = add i32 8, 0
	%reg_70 = add i32 %reg_115, %reg_69
	%reg_72 = add i32 3, 0
	%reg_73 = add i32 %reg_126, %reg_72
	br label %Block29
Block28:
	%reg_75 = add i32 10, 0
	%reg_76 = srem i32 %reg_104, %reg_75
	%reg_77 = add i32 8, 0
	%reg_78 = icmp eq i32 %reg_76, %reg_77
	br i1 %reg_78, label %Block30, label %Block31
Block29:
	%reg_112 = phi i32 [ %reg_70, %Block27 ], [ %reg_113, %Block32 ]
	%reg_117 = phi i32 [ %reg_73, %Block27 ], [ %reg_118, %Block32 ]
	br label %Block26
Block30:
	%reg_80 = add i32 9, 0
	%reg_81 = add i32 %reg_115, %reg_80
	%reg_83 = add i32 4, 0
	%reg_84 = add i32 %reg_126, %reg_83
	br label %Block32
Block31:
	%reg_86 = add i32 10, 0
	%reg_87 = srem i32 %reg_104, %reg_86
	%reg_88 = add i32 9, 0
	%reg_89 = icmp eq i32 %reg_87, %reg_88
	br i1 %reg_89, label %Block33, label %Block34
Block32:
	%reg_113 = phi i32 [ %reg_81, %Block30 ], [ %reg_114, %Block34 ]
	%reg_118 = phi i32 [ %reg_84, %Block30 ], [ %reg_119, %Block34 ]
	br label %Block29
Block33:
	%reg_91 = add i32 10, 0
	%reg_92 = add i32 %reg_115, %reg_91
	%reg_94 = add i32 11, 0
	%reg_95 = add i32 %reg_126, %reg_94
	br label %Block34
Block34:
	%reg_114 = phi i32 [ %reg_115, %Block31 ], [ %reg_92, %Block33 ]
	%reg_119 = phi i32 [ %reg_126, %Block31 ], [ %reg_95, %Block33 ]
	br label %Block32
}
