/* Small projected fighter edges usually span under 32 pixels on both axes.
   The table stores the exact signed edge step's magnitude. Larger edges
   keep the unrestricted division used by the clipped world geometry. */
/* Constant expressions generate every supported slope at compile time. */
#define HD3_STEP8(d,n) ((n)*256/(d)),(((n)+1)*256/(d)),(((n)+2)*256/(d)),(((n)+3)*256/(d)), \
                       (((n)+4)*256/(d)),(((n)+5)*256/(d)),(((n)+6)*256/(d)),(((n)+7)*256/(d))
#define HD3_STEP_ROW(d) {HD3_STEP8(d,0), HD3_STEP8(d,8), HD3_STEP8(d,16), HD3_STEP8(d,24)}
static const uint16_t hd3_edge_step[32][32]={
 {0},HD3_STEP_ROW(1),HD3_STEP_ROW(2),HD3_STEP_ROW(3),
 HD3_STEP_ROW(4),HD3_STEP_ROW(5),HD3_STEP_ROW(6),HD3_STEP_ROW(7),
 HD3_STEP_ROW(8),HD3_STEP_ROW(9),HD3_STEP_ROW(10),HD3_STEP_ROW(11),
 HD3_STEP_ROW(12),HD3_STEP_ROW(13),HD3_STEP_ROW(14),HD3_STEP_ROW(15),
 HD3_STEP_ROW(16),HD3_STEP_ROW(17),HD3_STEP_ROW(18),HD3_STEP_ROW(19),
 HD3_STEP_ROW(20),HD3_STEP_ROW(21),HD3_STEP_ROW(22),HD3_STEP_ROW(23),
 HD3_STEP_ROW(24),HD3_STEP_ROW(25),HD3_STEP_ROW(26),HD3_STEP_ROW(27),
 HD3_STEP_ROW(28),HD3_STEP_ROW(29),HD3_STEP_ROW(30),HD3_STEP_ROW(31)
};
#undef HD3_STEP_ROW
#undef HD3_STEP8
static inline int hd3_step(int dx,int dy){
 unsigned mag=hd_mesh_abs(dx);
 if((unsigned)dy<32u&&mag<32u){
  int step=hd3_edge_step[dy][mag];return dx<0?-step:step;
 }
 return dx*256/dy;
}

