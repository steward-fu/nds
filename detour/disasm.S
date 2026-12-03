/*
 * LGPL-2.1 License
 * (C) 2026 Steward Fu <steward.fu:gmail.com>
 */

#if defined(PFC)
.macro pfc var:req
    stmdb sp!, {r0, r1}
    ldr r0, =pfc_\var
    ldr r1, [r0]
    add r1, r1, #1
    str r1, [r0]
    ldmia sp!, {r0, r1}
.endm
#endif

    .global render_polygon_setup_perspective_steps
render_polygon_setup_perspective_steps:
#if defined(PFC)
    pfc render_polygon_setup_perspective_steps
#endif
    080c1cd4 10 8b 2d ed     vpush      {d8,d9,d10,d11,d12,d13,d14,d15}
LAB_080c1cd8:
    080c1cd8 ad 02 21 f4     vld1.32    {d0,d1,d2,d3},[r1@128]!
    080c1cdc ad 82 22 f4     vld1.32    {d8,d9,d10,d11},[r2@128]!
    080c1ce0 ad 42 21 f4     vld1.32    {d4,d5,d6,d7},[r1@128]!
    080c1ce4 ad c2 22 f4     vld1.32    {d12,d13,d14,d15},[r2@128]!
    080c1ce8 48 05 fb f3     vrecpe.f32 q8,q4
    080c1cec 4a 25 fb f3     vrecpe.f32 q9,q5
    080c1cf0 4c 45 fb f3     vrecpe.f32 q10,q6
    080c1cf4 4e 65 fb f3     vrecpe.f32 q11,q7
    080c1cf8 d8 8f 40 f2     vrecps.f32 q12,q8,q4
    080c1cfc da af 42 f2     vrecps.f32 q13,q9,q5
    080c1d00 dc cf 44 f2     vrecps.f32 q14,q10,q6
    080c1d04 de ef 46 f2     vrecps.f32 q15,q11,q7
    080c1d08 f8 0d 40 f3     vmul.f32   q8,q8,q12
    080c1d0c fa 2d 42 f3     vmul.f32   q9,q9,q13
    080c1d10 fc 4d 44 f3     vmul.f32   q10,q10,q14
    080c1d14 fe 6d 46 f3     vmul.f32   q11,q11,q15
    080c1d18 d8 8f 40 f2     vrecps.f32 q12,q8,q4
    080c1d1c da af 42 f2     vrecps.f32 q13,q9,q5
    080c1d20 dc cf 44 f2     vrecps.f32 q14,q10,q6
    080c1d24 de ef 46 f2     vrecps.f32 q15,q11,q7
    080c1d28 f8 0d 40 f3     vmul.f32   q8,q8,q12
    080c1d2c fa 2d 42 f3     vmul.f32   q9,q9,q13
    080c1d30 fc 4d 44 f3     vmul.f32   q10,q10,q14
    080c1d34 fe 6d 46 f3     vmul.f32   q11,q11,q15
    080c1d38 70 0d 00 f3     vmul.f32   q0,q0,q8
    080c1d3c 72 2d 02 f3     vmul.f32   q1,q1,q9
    080c1d40 74 4d 04 f3     vmul.f32   q2,q2,q10
    080c1d44 76 6d 06 f3     vmul.f32   q3,q3,q11
    080c1d48 50 0f b1 f2     vcvt.s32   q0,q0,#0xf
    080c1d4c 52 2f b1 f2     vcvt.s32   q1,q1,#0xf
    080c1d50 54 4f b1 f2     vcvt.s32   q2,q2,#0xf
    080c1d54 56 6f b1 f2     vcvt.s32   q3,q3,#0xf
    080c1d58 00 02 b6 f3     vmovn.i32  d0,q0
    080c1d5c 02 12 b6 f3     vmovn.i32  d1,q1
    080c1d60 04 22 b6 f3     vmovn.i32  d2,q2
    080c1d64 06 32 b6 f3     vmovn.i32  d3,q3
    080c1d68 ad 02 00 f4     vst1.32    {d0,d1,d2,d3},[r0@128]!
    080c1d6c 10 30 53 e2     subs       r3,r3,#0x10
    080c1d70 d8 ff ff ca     bgt        LAB_080c1cd8
    080c1d74 10 8b bd ec     vpop       {d8,d9,d10,d11,d12,d13,d14,d15}
    080c1d78 1e ff 2f e1     bx         lr

    .global render_scanline_palette_lookup_8bpp
render_scanline_palette_lookup_8bpp:
#if defined(PFC)
    pfc render_scanline_palette_lookup_8bpp
#endif
    080bcab0 fe c0 a0 e3     mov        r12,#0xfe
    080bcab4 f0 47 2d e9     stmdb      sp!,{r4,r5,r6,r7,r8,r9,r10,lr}
    080bcab8 1f cc 8c e3     orr        r12,r12,#0x1f00
    080bcabc 00 f0 20 e3     nop
LAB_080bcac0:
    080bcac0 00 40 91 e5     ldr        r4,[r1,#0x0]
    080bcac4 08 30 53 e2     subs       r3,r3,#0x8
    080bcac8 04 50 91 e5     ldr        r5,[r1,#0x4]
    080bcacc 08 60 91 e5     ldr        r6,[r1,#0x8]
    080bcad0 84 80 0c e0     and        r8,r12,r4, lsl #0x1
    080bcad4 0c 70 91 e5     ldr        r7,[r1,#0xc]
    080bcad8 a4 47 0c e0     and        r4,r12,r4, lsr #0xf
    080bcadc b8 80 92 e1     ldrh       r8,[r2,r8]
    080bcae0 85 90 0c e0     and        r9,r12,r5, lsl #0x1
    080bcae4 b4 40 92 e1     ldrh       r4,[r2,r4]
    080bcae8 a5 57 0c e0     and        r5,r12,r5, lsr #0xf
    080bcaec b9 90 92 e1     ldrh       r9,[r2,r9]
    080bcaf0 86 a0 0c e0     and        r10,r12,r6, lsl #0x1
    080bcaf4 b5 50 92 e1     ldrh       r5,[r2,r5]
    080bcaf8 a6 67 0c e0     and        r6,r12,r6, lsr #0xf
    080bcafc ba a0 92 e1     ldrh       r10,[r2,r10]
    080bcb00 87 e0 0c e0     and        lr,r12,r7, lsl #0x1
    080bcb04 b6 60 92 e1     ldrh       r6,[r2,r6]
    080bcb08 a7 77 0c e0     and        r7,r12,r7, lsr #0xf
    080bcb0c be e0 92 e1     ldrh       lr,[r2,lr]
    080bcb10 04 88 88 e1     orr        r8,r8,r4, lsl #0x10
    080bcb14 10 80 80 e4     str        r8,[r0],#0x10
    080bcb18 05 98 89 e1     orr        r9,r9,r5, lsl #0x10
    080bcb1c b7 70 92 e1     ldrh       r7,[r2,r7]
    080bcb20 06 a8 8a e1     orr        r10,r10,r6, lsl #0x10
    080bcb24 0c 90 00 e5     str        r9,[r0,#-0xc]
    080bcb28 07 e8 8e e1     orr        lr,lr,r7, lsl #0x10
    080bcb2c 08 a0 00 e5     str        r10,[r0,#-0x8]
    080bcb30 10 10 81 e2     add        r1,r1,#0x10
    080bcb34 04 e0 00 e5     str        lr,[r0,#-0x4]
    080bcb38 e0 ff ff 5a     bpl        LAB_080bcac0
    080bcb3c f0 87 bd e8     ldmia      sp!,{r4,r5,r6,r7,r8,r9,r10,pc}
    080bcb40 01 40 2d e9     stmdb      sp!,{r0,lr}

    .global render_polygon_writeback_1x
render_polygon_writeback_1x:
#if defined(PFC)
    pfc render_polygon_writeback_1x
#endif
    080c3530 f0 4f 2d e9     stmdb      sp!,{r4,r5,r6,r7,r8,r9,r10,r11,lr}
    080c3534 24 c0 9d e5     ldr        r12,[sp,#param_5]
    080c3538 16 0d 80 e2     add        param_1,param_1,#0x580
    080c353c 28 e0 9d e5     ldr        lr,[sp,#param_6]
    080c3540 2c 40 9d e5     ldr        r4,[sp,#param_7]
    080c3544 0c cc a0 e1     mov        r12,r12, lsl #0x18
    080c3548 30 50 9d e5     ldr        r5,[sp,#param_8]
    080c354c 00 f0 20 e3     nop
LAB_080c3550:
    080c3550 b0 60 d0 e1     ldrh       r6,[param_1,#0x0]
    080c3554 b0 70 90 e5     ldr        r7,[param_1,#0xb0]
    080c3558 04 00 80 e2     add        param_1,param_1,#0x4
    080c355c 06 81 81 e0     add        r8,param_2,r6, lsl #0x2
    080c3560 57 70 ef e7     ubfx       r7,r7,#0x0,#0x10
    080c3564 06 91 82 e0     add        r9,param_3,r6, lsl #0x2
LAB_080c3568:
    080c3568 01 60 d5 e4     ldrb       r6,[r5],#0x1
    080c356c 04 a0 94 e4     ldr        r10,[r4],#0x4
    080c3570 04 b0 9e e4     ldr        r11,[lr],#0x4
    080c3574 0c a0 8a e1     orr        r10,r10,r12
    080c3578 00 00 56 e3     cmp        r6,#0x0
    080c357c 00 a0 89 15     strne      r10,[r9,#0x0]
    080c3580 04 90 89 e2     add        r9,r9,#0x4
    080c3584 00 b0 88 15     strne      r11,[r8,#0x0]
    080c3588 04 80 88 e2     add        r8,r8,#0x4
    080c358c 01 70 57 e2     subs       r7,r7,#0x1
    080c3590 f4 ff ff 1a     bne        LAB_080c3568
    080c3594 01 1b 81 e2     add        param_2,param_2,#0x400
    080c3598 01 2b 82 e2     add        param_3,param_3,#0x400
    080c359c 01 30 53 e2     subs       param_4,param_4,#0x1
    080c35a0 ea ff ff 1a     bne        LAB_080c3550
    080c35a4 f0 8f bd e8     ldmia      sp!,{r4,r5,r6,r7,r8,r9,r10,r11,pc}

    .global initialize_spu_noise_table
initialize_spu_noise_table:
#if defined(PFC)
    pfc initialize_spu_noise_table
#endif
    0808de54 30 20 9f e5     ldr        r2,[DAT_0808de8c]
    0808de58 ff 3f 07 e3     movw       r3,#0x7fff
    0808de5c 2c c0 9f e5     ldr        r12,[DAT_0808de90]
LAB_0808de60:
    0808de60 01 10 03 e2     and        poly_out,r3,#0x1
    0808de64 a3 30 a0 e1     mov        r3,r3, lsr #0x1
    0808de68 00 00 51 e3     cmp        poly_out,#0x0
    0808de6c 7f 10 a0 13     movne      poly_out,#0x7f
    0808de70 7f 10 e0 03     mvneq      poly_out,#0x7f
    0808de74 06 0a 23 e2     eor        r0,r3,#0x6000
    0808de78 00 30 a0 11     cpyne      r3,r0
    0808de7c 01 10 e2 e5     strb       poly_out,[r2,#0x1]!=>noise_samples
    0808de80 0c 00 52 e1     cmp        r2,r12
    0808de84 f5 ff ff 1a     bne        LAB_0808de60
    0808de88 1e ff 2f e1     bx         lr
DAT_0808de8c:
    0808de8c 1f 15 ee 0a     .word 0xAEE151F
DAT_0808de90:
    0808de90 1e 95 ee 0a     .word 0xAEE951E

    .global initialize_rtc
initialize_rtc:
#if defined(PFC)
    pfc initialize_rtc
#endif
        080923b0 00 10 80 e5     str        system,[r0,#rtc->system]
        080923b4 1e ff 2f e1     bx         lr

    .global initialize_translation_cache
initialize_translation_cache:
#if defined(PFC)
    pfc initialize_translation_cache
#endif
        080b8914 53 07 80 e2     add        translation_cache,translation_cache,#0x14c0000
        080b8918 00 30 a0 e3     mov        r3,#0x0
        080b891c 1a 0a 80 e2     add        translation_cache,translation_cache,#0x1a000
        080b8920 e8 30 80 e5     str        r3,[r0,#translation_cache+0xe8]
        080b8924 ec 30 80 e5     str        r3,[r0,#translation_cache+0xec]
        080b8928 1e ff 2f e1     bx         lr
