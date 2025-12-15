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
	%reg_4 = call i32 @getint()
	%reg_6 = call i32 @getint()
	%reg_8 = call i32 @getint()
	%reg_10 = call i32 @getint()
	%reg_12 = call i32 @getint()
	%reg_14 = call i32 @getint()
	%reg_16 = call i32 @getint()
	%reg_18 = call i32 @getint()
	%reg_20 = call i32 @getint()
	%reg_22 = call i32 @getint()
	%reg_24 = call i32 @getint()
	%reg_26 = call i32 @getint()
	%reg_28 = call i32 @getint()
	%reg_30 = call i32 @getint()
	%reg_32 = call i32 @getint()
	%reg_34 = call i32 @getint()
	%reg_36 = call i32 @getint()
	%reg_38 = call i32 @getint()
	%reg_40 = call i32 @getint()
	%reg_42 = call i32 @getint()
	%reg_44 = call i32 @getint()
	%reg_46 = call i32 @getint()
	%reg_48 = call i32 @getint()
	%reg_50 = call i32 @getint()
	%reg_52 = call i32 @getint()
	%reg_54 = call i32 @getint()
	%reg_56 = call i32 @getint()
	%reg_58 = call i32 @getint()
	%reg_60 = call i32 @getint()
	%reg_62 = call i32 @getint()
	%reg_64 = call i32 @getint()
	%reg_66 = call i32 @getint()
	%reg_68 = call i32 @getint()
	%reg_70 = call i32 @getint()
	%reg_74 = call i32 @getint()
	%reg_76 = call i32 @getint()
	%reg_78 = call i32 @getint()
	br label %Block2
Block2:
	br label %Block3
Block3:
	%reg_200 = phi i32 [ 0, %Block2 ], [ %reg_196, %Block7 ]
	%reg_201 = phi i32 [ 0, %Block2 ], [ %reg_193, %Block7 ]
	%reg_81 = icmp slt i32 %reg_200, %reg_74
	br i1 %reg_81, label %Block4, label %Block5
Block4:
	%reg_85 = srem i32 %reg_2, %reg_76
	%reg_88 = srem i32 %reg_4, %reg_76
	%reg_89 = add i32 %reg_85, %reg_88
	%reg_92 = srem i32 %reg_6, %reg_76
	%reg_93 = add i32 %reg_89, %reg_92
	%reg_96 = srem i32 %reg_8, %reg_76
	%reg_97 = add i32 %reg_93, %reg_96
	%reg_100 = srem i32 %reg_10, %reg_76
	%reg_101 = add i32 %reg_97, %reg_100
	%reg_104 = srem i32 %reg_12, %reg_76
	%reg_105 = add i32 %reg_101, %reg_104
	%reg_108 = srem i32 %reg_14, %reg_76
	%reg_109 = add i32 %reg_105, %reg_108
	%reg_111 = add i32 %reg_109, %reg_16
	%reg_113 = add i32 %reg_111, %reg_18
	%reg_115 = add i32 %reg_113, %reg_20
	%reg_117 = add i32 %reg_115, %reg_22
	%reg_119 = add i32 %reg_117, %reg_24
	%reg_121 = add i32 %reg_119, %reg_26
	%reg_123 = add i32 %reg_121, %reg_28
	%reg_125 = add i32 %reg_123, %reg_30
	%reg_127 = add i32 %reg_125, %reg_32
	%reg_129 = add i32 %reg_127, %reg_34
	%reg_130 = add i32 2, 0
	%reg_132 = mul i32 %reg_130, %reg_36
	%reg_133 = add i32 %reg_129, %reg_132
	%reg_135 = add i32 %reg_133, %reg_38
	%reg_137 = add i32 %reg_135, %reg_40
	%reg_139 = add i32 %reg_137, %reg_42
	%reg_141 = add i32 %reg_139, %reg_44
	%reg_143 = add i32 %reg_141, %reg_46
	%reg_145 = add i32 %reg_143, %reg_48
	%reg_147 = add i32 %reg_145, %reg_50
	%reg_149 = add i32 324, 0
	%reg_150 = srem i32 %reg_52, %reg_149
	%reg_151 = add i32 %reg_147, %reg_150
	%reg_153 = add i32 4, 0
	%reg_154 = sdiv i32 %reg_54, %reg_153
	%reg_155 = add i32 %reg_151, %reg_154
	%reg_157 = add i32 22, 0
	%reg_158 = mul i32 %reg_56, %reg_157
	%reg_159 = add i32 %reg_155, %reg_158
	%reg_161 = add i32 5, 0
	%reg_162 = mul i32 %reg_58, %reg_161
	%reg_163 = add i32 %reg_159, %reg_162
	%reg_165 = add i32 3, 0
	%reg_166 = mul i32 %reg_16, %reg_165
	%reg_167 = add i32 %reg_163, %reg_166
	%reg_169 = add i32 %reg_167, %reg_60
	%reg_171 = sub i32 %reg_169, %reg_62
	%reg_173 = sub i32 %reg_171, %reg_64
	%reg_175 = add i32 %reg_173, %reg_66
	%reg_177 = add i32 100, 0
	%reg_178 = mul i32 %reg_68, %reg_177
	%reg_180 = sdiv i32 %reg_178, %reg_70
	%reg_181 = add i32 %reg_175, %reg_180
	%reg_182 = add i32 %reg_201, %reg_181
	%reg_184 = add i32 0, 0
	%reg_185 = icmp ne i32 %reg_78, %reg_184
	br i1 %reg_185, label %Block6, label %Block7
Block5:
	call void @putint(i32 %reg_201)
	%reg_198 = add i32 10, 0
	call void @putch(i32 %reg_198)
	%reg_199 = add i32 0, 0
	ret i32 %reg_199
Block6:
	%reg_189 = sdiv i32 %reg_2, %reg_78
	%reg_190 = add i32 %reg_182, %reg_189
	br label %Block7
Block7:
	%reg_202 = phi i32 [ %reg_182, %Block4 ], [ %reg_190, %Block6 ]
	%reg_192 = add i32 998244353, 0
	%reg_193 = srem i32 %reg_202, %reg_192
	%reg_195 = add i32 1, 0
	%reg_196 = add i32 %reg_200, %reg_195
	br label %Block3
}
