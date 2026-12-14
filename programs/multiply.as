	lw	0	2	mcand	reg2 = multiplicand, shifted left on every step
	lw	0	3	mplier	reg3 = multiplier
	lw	0	4	one	reg4 = mask of the current multiplier bit
	lw	0	5	maxbit	reg5 = number of bits left to check
	lw	0	6	neg1	reg6 = -1
	add	0	0	1	reg1 = product = 0
loop	nand	3	4	7	reg7 = ~(mplier & mask)
	nand	7	7	7	reg7 = mplier & mask
	beq	7	0	skip	bit is 0: nothing to add
	add	1	2	1	product += shifted multiplicand
skip	add	2	2	2	multiplicand <<= 1
	add	4	4	4	mask <<= 1
	add	5	6	5	one bit less to check
	beq	5	0	done	all bits checked
	beq	0	0	loop	check the next bit
done	halt				reg1 = mcand * mplier
mcand	.fill	32766			multiplicand (15-bit positive number)
mplier	.fill	10383			multiplier (15-bit positive number)
one	.fill	1
maxbit	.fill	15			operand width in bits
neg1	.fill	-1
