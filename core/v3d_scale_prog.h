/* v3d_scale_prog.h: made by tools/qpu/mkscale (Mesa's QPU packer),
   V3D 4.2. PRESENT's scaling program (0.38); its uniforms are listed
   in tools/qpu/mkscale.c and built by v3d_scale.h. */
#define V3D_SCALE_ROWS 16
#define V3D_SCALE_GROUP 4
#define V3D_SCALE_THREADS 1
static const uint64_t v3d_scale_prog[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839004ull,	/* shl rf21, r1, 4               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
