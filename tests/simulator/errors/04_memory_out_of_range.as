	lw	0	1	big	reg1 = 2^25 (first address past the end of memory)
	lw	1	2	0	load from a missing cell
	halt
big	.fill	33554432
