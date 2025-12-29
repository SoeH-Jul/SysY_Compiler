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
@loopCount = global i32 0

; Function Definitions
define i32 @func(i32 %reg_1, i32 %reg_2, i32 %reg_3, i32 %reg_4, i32 %reg_5, i32 %reg_6, i32 %reg_7, i32 %reg_8, i32 %reg_9, i32 %reg_10, i32 %reg_11, i32 %reg_12, i32 %reg_13, i32 %reg_14, i32 %reg_15)
{
Block0:
	br label %Block1
Block1:
	br label %Block2
Block2:
	%reg_40 = add i32 %reg_1, %reg_2
	%reg_42 = add i32 %reg_40, %reg_3
	%reg_44 = add i32 %reg_42, %reg_4
	%reg_46 = add i32 %reg_44, %reg_5
	%reg_48 = add i32 %reg_46, %reg_6
	%reg_50 = add i32 %reg_48, %reg_7
	%reg_52 = add i32 %reg_50, %reg_8
	%reg_54 = add i32 %reg_52, %reg_9
	%reg_56 = add i32 %reg_54, %reg_10
	%reg_58 = add i32 %reg_56, %reg_11
	%reg_60 = add i32 %reg_58, %reg_12
	%reg_62 = add i32 %reg_60, %reg_13
	%reg_64 = add i32 %reg_62, %reg_14
	%reg_66 = add i32 %reg_64, %reg_15
	%reg_67 = add i32 0, %reg_66
	%reg_98 = add i32 %reg_67, %reg_66
	%reg_129 = add i32 %reg_98, %reg_66
	%reg_160 = add i32 %reg_129, %reg_66
	%reg_191 = add i32 %reg_160, %reg_66
	%reg_222 = add i32 %reg_191, %reg_66
	%reg_253 = add i32 %reg_222, %reg_66
	%reg_284 = add i32 %reg_253, %reg_66
	%reg_315 = add i32 0, 0
	%reg_316 = mul i32 %reg_66, %reg_315
	%reg_3387 = add i32 100, 0
	%reg_3393 = add i32 1500000001, 0
	%reg_3396 = add i32 1, 0
	br label %Block3
Block3:
	%reg_3410 = phi i32 [ 0, %Block2 ], [ %reg_3394, %Block34 ]
	%reg_3411 = phi i32 [ 0, %Block2 ], [ %reg_3397, %Block34 ]
	%reg_35 = load i32, ptr @loopCount
	%reg_36 = icmp slt i32 %reg_3411, %reg_35
	br i1 %reg_36, label %Block4, label %Block5
Block4:
	%reg_317 = icmp eq i32 %reg_284, %reg_316
	br i1 %reg_317, label %Block6, label %Block7
Block5:
	ret i32 %reg_3410
Block6:
	br label %Block8
Block7:
	%reg_349 = add i32 1, 0
	%reg_350 = mul i32 %reg_66, %reg_349
	%reg_351 = icmp eq i32 %reg_284, %reg_350
	br i1 %reg_351, label %Block9, label %Block10
Block8:
	%reg_3400 = phi i32 [ %reg_315, %Block6 ], [ %reg_3401, %Block11 ]
	%reg_621 = mul i32 %reg_3400, %reg_66
	%reg_652 = add i32 %reg_621, %reg_66
	%reg_683 = add i32 %reg_652, %reg_66
	%reg_714 = add i32 %reg_683, %reg_66
	%reg_745 = add i32 %reg_714, %reg_66
	%reg_776 = add i32 %reg_745, %reg_66
	%reg_807 = add i32 %reg_776, %reg_66
	%reg_838 = add i32 %reg_807, %reg_66
	%reg_869 = add i32 %reg_838, %reg_66
	%reg_900 = add i32 %reg_869, %reg_66
	%reg_931 = add i32 %reg_900, %reg_66
	%reg_962 = add i32 %reg_931, %reg_66
	%reg_993 = add i32 %reg_962, %reg_66
	%reg_1024 = add i32 %reg_993, %reg_66
	%reg_1055 = add i32 %reg_1024, %reg_66
	%reg_1086 = add i32 %reg_1055, %reg_66
	%reg_1117 = add i32 %reg_1086, %reg_66
	%reg_1148 = add i32 %reg_1117, %reg_66
	%reg_1179 = add i32 %reg_1148, %reg_66
	%reg_1210 = add i32 %reg_1179, %reg_66
	%reg_1241 = add i32 %reg_1210, %reg_66
	%reg_1272 = add i32 %reg_1241, %reg_66
	%reg_1303 = add i32 %reg_1272, %reg_66
	%reg_1334 = add i32 %reg_1303, %reg_66
	%reg_1365 = add i32 %reg_1334, %reg_66
	%reg_1396 = add i32 %reg_1365, %reg_66
	%reg_1427 = add i32 %reg_1396, %reg_66
	%reg_1458 = add i32 %reg_1427, %reg_66
	%reg_1489 = add i32 %reg_1458, %reg_66
	%reg_1520 = add i32 %reg_1489, %reg_66
	%reg_1551 = add i32 %reg_1520, %reg_66
	%reg_1582 = add i32 %reg_1551, %reg_66
	%reg_1613 = add i32 %reg_1582, %reg_66
	%reg_1644 = add i32 %reg_1613, %reg_66
	%reg_1675 = add i32 %reg_1644, %reg_66
	%reg_1706 = add i32 %reg_1675, %reg_66
	%reg_1737 = add i32 %reg_1706, %reg_66
	%reg_1768 = add i32 %reg_1737, %reg_66
	%reg_1799 = add i32 %reg_1768, %reg_66
	%reg_1830 = add i32 %reg_1799, %reg_66
	%reg_1861 = add i32 %reg_1830, %reg_66
	%reg_1892 = add i32 %reg_1861, %reg_66
	%reg_1923 = add i32 %reg_1892, %reg_66
	%reg_1954 = add i32 %reg_1923, %reg_66
	%reg_1985 = add i32 %reg_1954, %reg_66
	%reg_2016 = add i32 %reg_1985, %reg_66
	%reg_2047 = add i32 %reg_2016, %reg_66
	%reg_2078 = add i32 %reg_2047, %reg_66
	%reg_2109 = add i32 %reg_2078, %reg_66
	%reg_2140 = add i32 %reg_2109, %reg_66
	%reg_2171 = add i32 %reg_2140, %reg_66
	%reg_2202 = add i32 %reg_2171, %reg_66
	%reg_2233 = add i32 %reg_2202, %reg_66
	%reg_2264 = add i32 %reg_2233, %reg_66
	%reg_2295 = add i32 %reg_2264, %reg_66
	%reg_2326 = add i32 %reg_2295, %reg_66
	%reg_2357 = add i32 %reg_2326, %reg_66
	%reg_2388 = add i32 %reg_2357, %reg_66
	%reg_2419 = add i32 %reg_2388, %reg_66
	%reg_2450 = add i32 %reg_2419, %reg_66
	%reg_2481 = add i32 %reg_2450, %reg_66
	%reg_2512 = add i32 %reg_2481, %reg_66
	%reg_2543 = add i32 %reg_2512, %reg_66
	%reg_2574 = add i32 %reg_2543, %reg_66
	%reg_2605 = add i32 %reg_2574, %reg_66
	%reg_2636 = add i32 %reg_2605, %reg_66
	%reg_2667 = add i32 %reg_2636, %reg_66
	%reg_2698 = add i32 %reg_2667, %reg_66
	%reg_2729 = add i32 %reg_2698, %reg_66
	%reg_2760 = add i32 %reg_2729, %reg_66
	%reg_2791 = add i32 %reg_2760, %reg_66
	%reg_2822 = add i32 %reg_2791, %reg_66
	%reg_2853 = add i32 %reg_2822, %reg_66
	%reg_2884 = add i32 %reg_2853, %reg_66
	%reg_2915 = add i32 %reg_2884, %reg_66
	%reg_2946 = add i32 %reg_2915, %reg_66
	%reg_2977 = add i32 %reg_2946, %reg_66
	%reg_3008 = add i32 %reg_2977, %reg_66
	%reg_3039 = add i32 %reg_3008, %reg_66
	%reg_3070 = add i32 %reg_3039, %reg_66
	%reg_3101 = add i32 %reg_3070, %reg_66
	%reg_3132 = add i32 %reg_3101, %reg_66
	%reg_3163 = add i32 %reg_3132, %reg_66
	%reg_3194 = add i32 %reg_3163, %reg_66
	%reg_3225 = add i32 %reg_3194, %reg_66
	%reg_3256 = add i32 %reg_3225, %reg_66
	%reg_3287 = add i32 %reg_3256, %reg_66
	%reg_3318 = add i32 %reg_3287, %reg_66
	%reg_3349 = add i32 %reg_3318, %reg_66
	%reg_3379 = icmp ne i32 %reg_66, 0
	br i1 %reg_3379, label %Block32, label %Block33
Block9:
	br label %Block11
Block10:
	%reg_383 = add i32 2, 0
	%reg_384 = mul i32 %reg_66, %reg_383
	%reg_385 = icmp eq i32 %reg_284, %reg_384
	br i1 %reg_385, label %Block12, label %Block13
Block11:
	%reg_3401 = phi i32 [ %reg_349, %Block9 ], [ %reg_3402, %Block14 ]
	br label %Block8
Block12:
	br label %Block14
Block13:
	%reg_417 = add i32 3, 0
	%reg_418 = mul i32 %reg_66, %reg_417
	%reg_419 = icmp eq i32 %reg_284, %reg_418
	br i1 %reg_419, label %Block15, label %Block16
Block14:
	%reg_3402 = phi i32 [ %reg_383, %Block12 ], [ %reg_3403, %Block17 ]
	br label %Block11
Block15:
	br label %Block17
Block16:
	%reg_451 = add i32 4, 0
	%reg_452 = mul i32 %reg_66, %reg_451
	%reg_453 = icmp eq i32 %reg_284, %reg_452
	br i1 %reg_453, label %Block18, label %Block19
Block17:
	%reg_3403 = phi i32 [ %reg_417, %Block15 ], [ %reg_3404, %Block20 ]
	br label %Block14
Block18:
	br label %Block20
Block19:
	%reg_485 = add i32 5, 0
	%reg_486 = mul i32 %reg_66, %reg_485
	%reg_487 = icmp eq i32 %reg_284, %reg_486
	br i1 %reg_487, label %Block21, label %Block22
Block20:
	%reg_3404 = phi i32 [ %reg_451, %Block18 ], [ %reg_3405, %Block23 ]
	br label %Block17
Block21:
	br label %Block23
Block22:
	%reg_519 = add i32 6, 0
	%reg_520 = mul i32 %reg_66, %reg_519
	%reg_521 = icmp eq i32 %reg_284, %reg_520
	br i1 %reg_521, label %Block24, label %Block25
Block23:
	%reg_3405 = phi i32 [ %reg_485, %Block21 ], [ %reg_3406, %Block26 ]
	br label %Block20
Block24:
	br label %Block26
Block25:
	%reg_553 = add i32 7, 0
	%reg_554 = mul i32 %reg_66, %reg_553
	%reg_555 = icmp eq i32 %reg_284, %reg_554
	br i1 %reg_555, label %Block27, label %Block28
Block26:
	%reg_3406 = phi i32 [ %reg_519, %Block24 ], [ %reg_3407, %Block29 ]
	br label %Block23
Block27:
	br label %Block29
Block28:
	%reg_587 = add i32 8, 0
	%reg_588 = mul i32 %reg_66, %reg_587
	%reg_589 = icmp eq i32 %reg_284, %reg_588
	br i1 %reg_589, label %Block30, label %Block31
Block29:
	%reg_3407 = phi i32 [ %reg_553, %Block27 ], [ %reg_3408, %Block31 ]
	br label %Block26
Block30:
	br label %Block31
Block31:
	%reg_3408 = phi i32 [ %reg_284, %Block28 ], [ %reg_587, %Block30 ]
	br label %Block29
Block32:
	%reg_3381 = add i32 1, 0
	%reg_3382 = mul i32 %reg_3349, %reg_3381
	br label %Block34
Block33:
	%reg_3385 = mul i32 %reg_3349, %reg_315
	br label %Block34
Block34:
	%reg_3409 = phi i32 [ %reg_3382, %Block32 ], [ %reg_3385, %Block33 ]
	%reg_3388 = sdiv i32 %reg_3409, %reg_3387
	%reg_3391 = add i32 %reg_3410, %reg_3388
	%reg_3394 = srem i32 %reg_3391, %reg_3393
	%reg_3397 = add i32 %reg_3411, %reg_3396
	br label %Block3
}

define i32 @main()
{
Block0:
	br label %Block1
Block1:
	%reg_1 = call i32 @getint()
	store i32 %reg_1, ptr @loopCount
	%reg_3 = call i32 @getint()
	%reg_5 = call i32 @getint()
	%reg_7 = call i32 @getint()
	%reg_10 = call i32 @getint()
	br label %Block2
Block2:
	%reg_21 = add i32 %reg_3, %reg_5
	%reg_24 = add i32 %reg_5, %reg_7
	%reg_26 = add i32 3, 0
	%reg_28 = mul i32 %reg_26, %reg_5
	%reg_29 = sub i32 %reg_21, %reg_28
	%reg_30 = add i32 2, 0
	%reg_32 = mul i32 %reg_30, %reg_5
	%reg_33 = add i32 %reg_29, %reg_32
	%reg_36 = add i32 %reg_24, %reg_33
	%reg_41 = add i32 1, 0
	br label %Block3
Block3:
	%reg_92 = phi i32 [ 10, %Block2 ], [ %reg_39, %Block4 ]
	%reg_94 = phi i32 [ 0, %Block2 ], [ %reg_42, %Block4 ]
	%reg_18 = icmp slt i32 %reg_94, %reg_10
	br i1 %reg_18, label %Block4, label %Block5
Block4:
	%reg_39 = add i32 %reg_92, %reg_36
	%reg_42 = add i32 %reg_94, %reg_41
	br label %Block3
Block5:
	%reg_49 = add i32 %reg_3, %reg_5
	%reg_52 = add i32 %reg_3, %reg_7
	%reg_55 = add i32 %reg_5, %reg_7
	%reg_60 = add i32 %reg_49, %reg_7
	%reg_65 = add i32 2, 0
	%reg_67 = mul i32 %reg_65, %reg_5
	%reg_69 = add i32 3, 0
	%reg_70 = sdiv i32 %reg_7, %reg_69
	%reg_74 = mul i32 %reg_69, %reg_5
	%reg_75 = add i32 %reg_3, %reg_74
	%reg_78 = mul i32 %reg_7, %reg_65
	%reg_79 = call i32 @func(i32 %reg_3, i32 %reg_5, i32 %reg_7, i32 %reg_49, i32 %reg_52, i32 %reg_55, i32 %reg_60, i32 %reg_3, i32 %reg_5, i32 %reg_7, i32 %reg_3, i32 %reg_67, i32 %reg_70, i32 %reg_75, i32 %reg_78)
	call void @putint(i32 %reg_79)
	%reg_82 = add i32 10, 0
	%reg_83 = icmp ne i32 %reg_92, %reg_82
	br i1 %reg_83, label %Block6, label %Block7
Block6:
	%reg_84 = add i32 63, 0
	call void @putch(i32 %reg_84)
	br label %Block7
Block7:
	%reg_93 = phi i32 [ %reg_92, %Block5 ], [ %reg_82, %Block6 ]
	call void @putch(i32 %reg_93)
	%reg_87 = add i32 0, 0
	ret i32 %reg_87
}
