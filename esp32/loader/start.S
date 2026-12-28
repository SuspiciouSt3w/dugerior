/* SPDX-License-Identifier: Apache-2.0 */
	.section .text.start, "ax"
	.literal_position
	.global _start
	.align 4
_start:
	movi	a0, 0
	wsr	a0, intenable
	movi	a0, 0x0f
	wsr	a0, ps
	rsync
	movi	a0, 0
	wsr	a0, windowbase
	rsync
	movi	a0, 1
	wsr	a0, windowstart
	rsync
	movi	a0, vektor
	wsr	a0, vecbase
	isync
	movi	a1, _stack0
	movi	a0, main
	callx0	a0
	movi	a2, boot_tags
	movi	a3, 0x400d0000
	jx	a3

/* Call a windowed ROM function from call0 code with rom(function, a, b, c, d, e, f) */
	.text
	.literal_position
	.align 4
	.global rom
rom:	addi	a1, a1, -32
	s32i	a12, a1, 0
	s32i	a13, a1, 4
	s32i	a14, a1, 8
	s32i	a15, a1, 12
	s32i	a0, a1, 16
	mov	a10, a3
	mov	a11, a4
	mov	a12, a5
	mov	a13, a6
	mov	a14, a7
	l32i	a15, a1, 32
	movi	a8, 0x4000f
	wsr	a8, ps
	rsync
	callx8	a2
	movi	a8, 0x0f
	wsr	a8, ps
	rsync
	mov	a2, a10
	l32i	a12, a1, 0
	l32i	a13, a1, 4
	l32i	a14, a1, 8
	l32i	a15, a1, 12
	l32i	a0, a1, 16
	addi	a1, a1, 32
	ret
	.section .vec, "ax"
	.align 1024
	.global vektor
vektor:
	.org vektor + 0x100
	.align 4
.Lk:	.long kayit
.Lu:	.long 0x3FF40000
yakala:	wsr	a2, excsave1
	l32r	a2, .Lk
	s32i	a3, a2, 0
	rsr	a3, exccause
	s32i	a3, a2, 4
	rsr	a3, excvaddr
	s32i	a3, a2, 8
	rsr	a3, epc1
	s32i	a3, a2, 12
	addi	a3, a3, 3
	wsr	a3, epc1
	l32i	a3, a2, 0
	rsr	a2, excsave1
	rsync
	rfe
cift:	l32r	a2, .Lu
	movi	a3, '!'
	s32i	a3, a2, 0
1:	j	1b
	.org vektor + 0x300
	j	yakala
	.org vektor + 0x340
	j	yakala
	.org vektor + 0x3c0
	j	cift
	.org vektor + 0x400
