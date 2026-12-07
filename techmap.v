// The logic is that we convert the Yosys internal word-level cells like `$and`
// into blackbox modules like `BL_e8_Bit_Adder`. These blackbox modules mimic
// actual logic components.

(* blackbox *) module BL_eAND_Gate(input a, input b, output q); endmodule
(* blackbox *) module BL_eNAND_Gate(input a, input b, output q); endmodule
(* blackbox *) module BL_eNOR_Gate(input a, input b, output q); endmodule
(* blackbox *) module BL_eNOT_Gate(input a, output q); endmodule
(* blackbox *) module BL_eOR_Gate(input a, input b, output q); endmodule
(* blackbox *) module BL_eXNOR_Gate(input a, input b, output q); endmodule
(* blackbox *) module BL_eXOR_Gate(input a, input b, output q); endmodule
(* blackbox *) module BL_e8_Bit_AND_Gate(input [7:0] a, output q); endmodule
(* blackbox *) module BL_e8_Bit_OR_Gate(input [7:0] a, output q); endmodule
(* blackbox *) module BL_e8_Bit_XNOR_Gate(input [7:0] a, output q); endmodule
(* blackbox *) module BL_e8_Bit_XOR_Gate(input [7:0] a, output q); endmodule
(* blackbox *) module BL_e8_Bit_NOR_Gate(input [7:0] a, output q); endmodule

(* blackbox *) module BL_e8_Bit_Buffer(
  input [7:0] a, input en, input inv, output [7:0] q
); endmodule

(* blackbox *) module BL_e8_Bit_2_1_Mux(
  input [7:0] a, input [7:0] b, input sel, output [7:0] q
); endmodule

(* blackbox *) module BL_eFull_Adder(
  input a, input b, input cin, output q, output cout
); endmodule

(* blackbox *) module BL_e8_Bit_Adder(
  input [7:0] a, input [7:0] b, input cin, output [7:0] q, output cout
); endmodule

(* blackbox *) module BL_e16_Bit_Adder(
  input [15:0] a, input [15:0] b, input cin, output [15:0] q, output cout
); endmodule

(* blackbox *) module BL_e2_Bit_Multiplier(
  input [1:0] a, input [1:0] b, output [3:0] q
); endmodule

(* blackbox *) module BL_e8_Bit_Multiplier(
  input [7:0] a, input [7:0] b, output [15:0] q
); endmodule

(* blackbox *) module BL_e16_Bit_Multiplier(
  input [15:0] a, input [15:0] b, output [31:0] q
); endmodule

(* blackbox *) module BL_e8_Bit_Divider(
  input [7:0] a, input [7:0] b, output [7:0] q, output [7:0] r
); endmodule

(* blackbox *) module BL_e16_Bit_Divider(
  input [15:0] a, input [15:0] b, output [15:0] q, output [15:0] r
); endmodule

(* blackbox *) module BL_eEEPROM #(parameter INIT = 1'bx)(
  input [7:0] addr, input [7:0] in, input set, input rst, output [7:0] out
); endmodule

(* blackbox *) module BL_e16_Bit_EEPROM #(parameter INIT = 1'bx)(
  input [15:0] addr, input [15:0] in, input set, input rst, output [15:0] out
); endmodule

(* blackbox *) module BL_e4_Bit_Register(
  input [3:0] in, input clk, input set, input load, input rst, output [3:0] out
); endmodule

(* blackbox *) module BL_e8_Bit_Register(
  input [7:0] in, input clk, input set, input load, input rst, output [7:0] out
); endmodule

// Helper module for doing addition.
module $__add_ #(
  parameter SIGNED = 0, parameter A_WIDTH = 0, parameter B_WIDTH = 0,
  parameter Q_WIDTH = 0
)(
  input [A_WIDTH-1:0] a, input [B_WIDTH-1:0] b, input cin,
  output [Q_WIDTH-1:0] q, output cout
);
  localparam W = A_WIDTH < B_WIDTH ? B_WIDTH : A_WIDTH;
  localparam N = (W + 15) / 16;
  localparam WP = N * 16;
  localparam PADW = WP - W;

  wire [WP-1:0] ap = SIGNED ? $signed(a) : a;
  wire [WP-1:0] bp = SIGNED ? $signed(b) : b;
  wire [WP-1:0] qp;
  wire [N:0] carries;
  assign carries[0] = cin;
  assign cout = carries[N];

  genvar i;
  generate
    for (i = 0; i < N; i = i + 1) begin
      wire [15:0] a_chunk = ap[i*16 +: 16];
      wire [15:0] b_chunk = bp[i*16 +: 16];
      wire [15:0] q_chunk;

      if (PADW >= 15) begin
        BL_eFull_Adder u(
          .a(a_chunk), .b(b_chunk), .cin(carries[i]), .q(q_chunk),
          .cout(carries[i+1])
        );

        assign q_chunk[15:1] = 0;
      end else if (PADW >= 8) begin
        BL_e8_Bit_Adder u(
          .a(a_chunk), .b(b_chunk), .cin(carries[i]), .q(q_chunk),
          .cout(carries[i+1])
        );

        assign q_chunk[15:8] = 0;
      end else begin
        BL_e16_Bit_Adder u(
          .a(a_chunk), .b(b_chunk), .cin(carries[i]), .q(q_chunk),
          .cout(carries[i+1])
        );
      end

      assign qp[i*16 +: 16] = q_chunk;
    end
  endgenerate

  assign q = qp;
endmodule

// Helper module for doing division.
module $__div_ #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter WIDTH = 0
)(
  input [A_WIDTH-1:0] a, input [B_WIDTH-1:0] b, output [WIDTH-1:0] q,
  output [WIDTH-1:0] r
);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  wire [15:0] ap = S ? $signed(a) : a;
  wire [15:0] bp = S ? $signed(b) : b;
  wire [15:0] qp;
  wire [15:0] rp;

  generate
    if (S) begin
      wire [15:0] abs_q;
      wire [15:0] abs_r;
      wire sgn = ap[15] ^ bp[15];

      $__div_ #(.A_WIDTH(16), .B_WIDTH(16), .WIDTH(16)) u(
        .a(ap[15] ? -ap : ap), .b(bp[15] ? -bp : bp), .q(abs_q), .r(abs_r)
      );

      assign qp = sgn ? -abs_q : abs_q;
      assign rp = sgn ? -abs_r : abs_r;
      assign q = $signed(qp);
      assign r = $signed(rp);
    end else begin
      BL_e16_Bit_Divider u(.a(ap), .b(bp), .q(qp), .r(rp));
      assign q = qp;
      assign r = rp;
    end
  endgenerate
endmodule

// Sum a list of numbers.
module $__reduce_add_ #(parameter W = 0, parameter H = 0)(
  input [W*H-1:0] a, output [W-1:0] q
);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam N = (H + 1) / 2;
  localparam HP = N * 2;

  wire [W*HP-1:0] ap = a;
  wire [W*N-1:0] sums;

  genvar i;
  generate
    if (H == 1) begin
      assign q = a;
    end else begin
      for (i = 0; i < N; i = i + 1) begin
        assign sums[i*W +: W] = ap[i*2*W +: W] + ap[(i*2+1)*W +: W];
      end

      $__reduce_add_ #(.W(W), .H(N)) v(.a(sums), .q(q));
    end
  endgenerate
endmodule

module $__sreg_ #(parameter WIDTH = 0)(
  input [WIDTH-1:0] in, input clk, input set, input rst,
  output [WIDTH-1:0] out
);
  localparam N = (WIDTH + 7) / 8;
  localparam WP = N * 8;
  localparam PADW = WP - WIDTH;

  wire [WP-1:0] inp = in;
  wire [WP-1:0] outp;

  genvar i;
  generate
    for (i = 0; i < N; i = i + 1) begin
      wire [7:0] in_chunk = inp[i*8 +: 8];
      wire [7:0] out_chunk;

      if (PADW >= 4) begin
        BL_e4_Bit_Register u(
          .in(in_chunk), .clk(clk), .set(set), .load(1), .rst(rst),
          .out(out_chunk)
        );

        assign out_chunk[7:4] = 0;
      end else begin
        BL_e8_Bit_Register u(
          .in(in_chunk), .clk(clk), .set(set), .load(1), .rst(rst),
          .out(out_chunk)
        );
      end

      assign outp[i*8 +: 8] = out_chunk;
    end
  endgenerate

  assign out = outp;
endmodule

module $__areg_ #(parameter WIDTH = 0)(
  input [WIDTH-1:0] in, input set, input rst, output [WIDTH-1:0] out
);
  localparam N = (WIDTH + 15) / 16;
  localparam WP = N * 16;
  localparam PADW = WP - WIDTH;

  wire [WP-1:0] inp = in;
  wire [WP-1:0] outp;

  genvar i;
  generate
    for (i = 0; i < N; i = i + 1) begin
      wire [15:0] in_chunk = inp[i*16 +: 16];
      wire [15:0] out_chunk;

      if (PADW >= 8) begin
        BL_eEEPROM u(
          .addr(0), .in(in_chunk), .set(set), .rst(rst), .out(out_chunk)
        );

        assign out_chunk[15:8] = 0;
      end else begin
        BL_e16_Bit_EEPROM u(
          .addr(0), .in(in_chunk), .set(set), .rst(rst), .out(out_chunk)
        );
      end

      assign outp[i*16 +: 16] = out_chunk;
    end
  endgenerate

  assign out = outp;
endmodule

// Map `$__BL_mem8_` cells generated by the `memory_libmap` pass to EEPROMs.
module $__BL_mem8_ #(parameter INIT = 1'bx)(
  input [7:0] PORT_A_ADDR, input PORT_A_CLK, output [7:0] PORT_A_RD_DATA,
  input [7:0] PORT_A_WR_DATA, input PORT_A_WR_EN
);
  BL_eEEPROM #(.INIT(INIT)) u(
    .addr(PORT_A_ADDR), .in(PORT_A_WR_DATA), .set(PORT_A_CLK), .rst(0),
    .out(PORT_A_RD_DATA)
  );
endmodule

module $__BL_mem16_ #(parameter INIT = 1'bx)(
  input [15:0] PORT_A_ADDR, input PORT_A_CLK, output [15:0] PORT_A_RD_DATA,
  input [15:0] PORT_A_WR_DATA, input PORT_A_WR_EN
);
  BL_e16_Bit_EEPROM #(.INIT(INIT)) u(
    .addr(PORT_A_ADDR), .in(PORT_A_WR_DATA), .set(PORT_A_CLK), .rst(0),
    .out(PORT_A_RD_DATA)
  );
endmodule

// Map bitwise operations.
(* techmap_celltype = "$and $nand $nor $or $xnor $xor" *)
module $__bit_ #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  parameter _TECHMAP_CELLTYPE_ = "";

  localparam S = A_SIGNED && B_SIGNED;
  localparam W = A_WIDTH < B_WIDTH ? B_WIDTH : A_WIDTH;

  wire [W-1:0] Ap = S ? $signed(A) : A;
  wire [W-1:0] Bp = S ? $signed(B) : B;
  wire [W-1:0] Yp;

  genvar i;
  generate
    for (i = 0; i < W; i = i + 1) begin
      wire a = Ap[i];
      wire b = Bp[i];
      wire q;

      case (_TECHMAP_CELLTYPE_)
        "$and": BL_eAND_Gate u(.a(a), .b(b), .q(q));
        "$nand": BL_eNAND_Gate u(.a(a), .b(b), .q(q));
        "$nor": BL_eNOR_Gate u(.a(a), .b(b), .q(q));
        "$or": BL_eOR_Gate u(.a(a), .b(b), .q(q));
        "$xnor": BL_eXNOR_Gate u(.a(a), .b(b), .q(q));
        "$xor": BL_eXOR_Gate u(.a(a), .b(b), .q(q));
      endcase

      assign Yp[i] = q;
    end
  endgenerate

  assign Y = S ? $signed(Yp) : Yp;
endmodule

// Bitwise NOT.
module \$not #(
  parameter A_SIGNED = 0, parameter A_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, output [Y_WIDTH-1:0] Y);
  localparam N = (A_WIDTH + 7) / 8;
  localparam WP = N * 8;
  localparam PADW = WP - A_WIDTH;

  wire [WP-1:0] Ap = A_SIGNED ? $signed(A) : A;
  wire [WP-1:0] Yp;

  genvar i;
  generate
    for (i = 0; i < N; i = i + 1) begin
      wire [7:0] a = Ap[i*8 +: 8];
      wire [7:0] q;

      if (PADW >= 7) begin
        BL_eNOT_Gate u(.a(a), .q(q));
        assign q[7:1] = 0;
      end else begin
        BL_e8_Bit_Buffer u(.a(a), .en(1), .inv(1), .q(q));
      end

      assign Yp[i*8 +: 8] = q;
    end
  endgenerate

  assign Y = A_SIGNED ? $signed(Yp) : Yp;
endmodule

// Bitwise reductions.
(* techmap_celltype
  = "$reduce_and $reduce_or $reduce_xnor $reduce_xor $logic_not" *)
module $__reduce_ #(
  parameter A_SIGNED = 0, parameter A_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";
  parameter _TECHMAP_CELLTYPE_ = "";

  localparam N = (A_WIDTH + 7) / 8;
  localparam WP = N * 8;
  localparam PADW = WP - A_WIDTH;
  localparam ID = _TECHMAP_CELLTYPE_ == "$reduce_and";

  wire [WP-1:0] Ap = {{PADW{ID[0]}}, A};
  wire [N-1:0] reduced;

  genvar i;
  generate
    if (A_WIDTH == 1) begin
      assign Y = Ap;
    end else begin
      for (i = 0; i < N; i = i + 1) begin
        wire [7:0] a = Ap[i*8 +: 8];
        wire q;

        case (_TECHMAP_CELLTYPE_)
          "$reduce_and":
            if (PADW >= 6) begin
              BL_eAND_Gate u(.a(a[0]), .b(a[1]), .q(q));
            end else begin
              BL_e8_Bit_AND_Gate u(.a(a), .q(q));
            end
          "$reduce_or":
            if (PADW >= 6) begin
              BL_eOR_Gate u(.a(a[0]), .b(a[1]), .q(q));
            end else begin
              BL_e8_Bit_OR_Gate u(.a(a), .q(q));
            end
          "$reduce_xnor":
            if (PADW >= 6) begin
              BL_eXNOR_Gate u(.a(a[0]), .b(a[1]), .q(q));
            end else begin
              BL_e8_Bit_XNOR_Gate u(.a(a), .q(q));
            end
          "$reduce_xor":
            if (PADW >= 6) begin
              BL_eXOR_Gate u(.a(a[0]), .b(a[1]), .q(q));
            end else begin
              BL_e8_Bit_XOR_Gate u(.a(a), .q(q));
            end
          "$logic_not":
            if (PADW >= 6) begin
              BL_eNOR_Gate u(.a(a[0]), .b(a[1]), .q(q));
            end else begin
              BL_e8_Bit_NOR_Gate u(.a(a), .q(q));
            end
        endcase

        assign reduced[i] = q;
      end

      case (_TECHMAP_CELLTYPE_)
        "$reduce_and": assign Y = &reduced;
        "$reduce_or": assign Y = |reduced;
        "$reduce_xnor": assign Y = ~^reduced;
        "$reduce_xor": assign Y = ^reduced;
        "$logic_not": assign Y = !reduced;
      endcase
    end
  endgenerate
endmodule

module \$reduce_bool #(
  parameter A_SIGNED = 0, parameter A_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  assign Y = |A;
endmodule

module \$neg #(
  parameter A_SIGNED = 0, parameter A_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  assign Y = ~(A_SIGNED ? $signed(A) : A) + 1;
endmodule

module \$add #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  localparam S = A_SIGNED && B_SIGNED;
  localparam W = A_WIDTH < B_WIDTH ? B_WIDTH : A_WIDTH;
  wire [W:0] q;

  $__add_ #(
    .SIGNED(S),
    .A_WIDTH(A_WIDTH),
    .B_WIDTH(B_WIDTH),
    .Q_WIDTH(Y_WIDTH)
  ) u(.a(A), .b(B), .cin(0), .q(q), .cout(q[W]));

  assign Y = S ? $signed(q) : q;
endmodule

module \$sub #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  localparam W = A_WIDTH < B_WIDTH ? B_WIDTH : A_WIDTH;
  wire [W:0] q;
  wire cout;

  $__add_ #(
    .SIGNED(S),
    .A_WIDTH(A_WIDTH),
    .B_WIDTH(B_WIDTH),
    .Q_WIDTH(Y_WIDTH)
  ) u(.a(A), .b(~B), .cin(1), .q(q), .cout(cout));

  assign q[W] = ~cout;
  assign Y = S ? $signed(q) : q;
endmodule

module \$mul #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  localparam W = A_WIDTH < B_WIDTH ? B_WIDTH : A_WIDTH;
  localparam N = (W + 15) / 16;
  localparam WP = N * 16;
  localparam PADW = WP - W;

  wire [WP-1:0] Ap = S ? $signed(A) : A;
  wire [WP-1:0] Bp = S ? $signed(B) : B;
  wire [WP*2-1:0] Yp;
  wire [WP-1:0] abs_Ap;
  wire [WP-1:0] abs_Bp;
  wire [WP*2-1:0] abs_Yp;

  genvar i;
  genvar j;
  generate
    if (S) begin
      assign abs_Ap = Ap[WP-1] ? -Ap : Ap;
      assign abs_Bp = Bp[WP-1] ? -Bp : Bp;
    end else begin
      assign abs_Ap = Ap;
      assign abs_Bp = Bp;
    end

    if (W <= 16) begin
      if (PADW >= 14) begin
        BL_e2_Bit_Multiplier u(.a(abs_Ap), .b(abs_Bp), .q(abs_Yp));
        assign abs_Yp[31:4] = 0;
      end else if (PADW >= 8) begin
        BL_e8_Bit_Multiplier u(.a(abs_Ap), .b(abs_Bp), .q(abs_Yp));
        assign abs_Yp[31:16] = 0;
      end else begin
        BL_e16_Bit_Multiplier u(.a(abs_Ap), .b(abs_Bp), .q(abs_Yp));
      end
    end else begin
      wire [N*N*WP*2-1:0] partials;
      for (i = 0; i < N; i = i + 1) begin
        for (j = 0; j < N; j = j + 1) begin
          wire [WP*2-1:0] partial = abs_Ap[i*16 +: 16] * abs_Bp[j*16 +: 16];
          assign partials[(i*N + j) * WP*2 +: WP*2] = partial << 16*(i+j);
        end
      end

      $__reduce_add_ #(.W(WP*2), .H(N*N)) u(.a(partials), .q(abs_Yp));
    end

    if (S) begin
      wire sgn = Ap[WP-1] ^ Bp[WP-1];
      assign Yp = sgn ? -abs_Yp : abs_Yp;
      assign Y = $signed(Yp);
    end else begin
      assign Yp = abs_Yp;
      assign Y = Yp;
    end
  endgenerate
endmodule

module \$div #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  generate
    if (A_WIDTH > 16 || B_WIDTH > 16) begin
      $warning("division operations wider than 16 bits are not supported");
      wire _TECHMAP_FAIL_ = 1;
    end
  endgenerate

  $__div_ #(
    .A_SIGNED(A_SIGNED), .B_SIGNED(B_SIGNED), .A_WIDTH(A_WIDTH),
    .B_WIDTH(B_WIDTH), .WIDTH(Y_WIDTH)
  ) u(.a(A), .b(B), .q(Y));
endmodule

module \$mod #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  generate
    if (A_WIDTH > 16 || B_WIDTH > 16) begin
      $warning("modulo operations wider than 16 bits are not supported");
      wire _TECHMAP_FAIL_ = 1;
    end
  endgenerate

  $__div_ #(
    .A_SIGNED(A_SIGNED), .B_SIGNED(B_SIGNED), .A_WIDTH(A_WIDTH),
    .B_WIDTH(B_WIDTH), .WIDTH(Y_WIDTH)
  ) u(.a(A), .b(B), .r(Y));
endmodule

module \$pow #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  generate
    if (Y_WIDTH) begin
      $warning("pow is not supported");
      wire _TECHMAP_FAIL_ = 1;
    end
  endgenerate
endmodule

module \$logic_and #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  assign Y = |A & |B;
endmodule

module \$logic_or #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  assign Y = |A | |B;
endmodule

module \$eq #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  assign Y = &((S ? $signed(A) : A) ~^ (S ? $signed(B) : B));
endmodule

module \$ne #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  assign Y = |((S ? $signed(A) : A) ^ (S ? $signed(B) : B));
endmodule

module \$eqx #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  assign Y = (S ? $signed(A) : A) == (S ? $signed(B) : B);
endmodule

module \$nex #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  assign Y = (S ? $signed(A) : A) != (S ? $signed(B) : B);
endmodule

module \$lt #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  localparam W = A_WIDTH < B_WIDTH ? B_WIDTH : A_WIDTH;
  wire [W-1:0] Ap = S ? $signed(A) : A;
  wire [W-1:0] Bp = S ? $signed(B) : B;
  wire b;
  wire [W-1:0] diff;
  assign {b, diff} = Ap - Bp;
  generate
    if (S) begin
      wire s = diff[W-1];
      wire As = A[A_WIDTH-1];
      assign Y = s ^ ((As ^ B[B_WIDTH-1]) & (s ^ As));
    end else begin
      assign Y = b;
    end
  endgenerate
endmodule

module \$ge #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  localparam W = A_WIDTH < B_WIDTH ? B_WIDTH : A_WIDTH;
  wire [W-1:0] Ap = S ? $signed(A) : A;
  wire [W-1:0] Bp = S ? $signed(B) : B;
  wire b;
  wire [W-1:0] diff;
  assign {b, diff} = Ap - Bp;
  generate
    if (S) begin
      wire s = diff[W-1];
      wire As = A[A_WIDTH-1];
      assign Y = s ~^ ((As ^ B[B_WIDTH-1]) & (s ^ As));
    end else begin
      assign Y = ~b;
    end
  endgenerate
endmodule

module \$gt #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  assign Y = (S ? $signed(B) : B) < ((S ? $signed(A) : A));
endmodule

module \$le #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam S = A_SIGNED && B_SIGNED;
  assign Y = (S ? $signed(B) : B) >= ((S ? $signed(A) : A));
endmodule

// Logical left shift.
module \$shl #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam N = $clog2(A_WIDTH+1);
  wire [A_WIDTH*(N+1)-1:0] chain;
  wire [N-1:0] Bp = B;
  assign chain[A_WIDTH-1:0] = A;
  wire do_fill;

  genvar i;
  generate
    if (B_WIDTH-1 >= N) begin
      assign do_fill = |B[B_WIDTH-1:N];
    end else begin
      assign do_fill = 0;
    end

    for (i = 0; i < N; i = i + 1) begin
      wire [A_WIDTH-1:0] v = chain[i*A_WIDTH +: A_WIDTH];
      assign chain[(i+1)*A_WIDTH +: A_WIDTH] = Bp[i] ? v << 2**i : v;
    end
  endgenerate

  wire [A_WIDTH-1:0] q = do_fill ? 0 : chain[N*A_WIDTH +: A_WIDTH];
  assign Y = A_SIGNED ? $signed(q) : q;
endmodule

// Logical right shift.
module \$shr #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam N = $clog2(A_WIDTH+1);
  wire [A_WIDTH*(N+1)-1:0] chain;
  wire [N-1:0] Bp = B;
  assign chain[A_WIDTH-1:0] = A;
  wire do_fill;

  genvar i;
  generate
    if (B_WIDTH-1 >= N) begin
      assign do_fill = |B[B_WIDTH-1:N];
    end else begin
      assign do_fill = 0;
    end

    for (i = 0; i < N; i = i + 1) begin
      wire [A_WIDTH-1:0] v = chain[i*A_WIDTH +: A_WIDTH];
      assign chain[(i+1)*A_WIDTH +: A_WIDTH] = Bp[i] ? v >> 2**i : v;
    end
  endgenerate

  wire [A_WIDTH-1:0] q = do_fill ? 0 : chain[N*A_WIDTH +: A_WIDTH];
  assign Y = A_SIGNED ? $signed(q) : q;
endmodule

// Arithmetic right shift.
module \$sshr #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  localparam N = $clog2(A_WIDTH+1);
  wire [A_WIDTH*(N+1)-1:0] chain;
  wire [N-1:0] Bp = B;
  assign chain[A_WIDTH-1:0] = A;
  wire [A_WIDTH-1:0] fill = {A_WIDTH{A[A_WIDTH-1]}};
  wire do_fill;

  genvar i;
  generate
    if (B_WIDTH-1 >= N) begin
      assign do_fill = |B[B_WIDTH-1:N];
    end else begin
      assign do_fill = 0;
    end

    for (i = 0; i < N; i = i + 1) begin
      wire [A_WIDTH-1:0] v = chain[i*A_WIDTH +: A_WIDTH];
      wire [A_WIDTH-1:0] shifted = {{2**i{A[A_WIDTH-1]}}, v[A_WIDTH-1:2**i]};
      assign chain[(i+1)*A_WIDTH +: A_WIDTH] = Bp[i] ? shifted : v;
    end
  endgenerate

  wire [A_WIDTH-1:0] q = do_fill ? fill : chain[N*A_WIDTH +: A_WIDTH];
  assign Y = A_SIGNED ? $signed(q) : q;
endmodule

// Arithmetic left shift.
module \$sshl #(
  parameter A_SIGNED = 0, parameter B_SIGNED = 0, parameter A_WIDTH = 0,
  parameter B_WIDTH = 0, parameter Y_WIDTH = 0
)(input [A_WIDTH-1:0] A, input [B_WIDTH-1:0] B, output [Y_WIDTH-1:0] Y);
  wire [1023:0] _TECHMAP_DO_ = "CONSTMAP; opt -full";

  generate
    if (A_SIGNED) begin
      assign Y = $signed(A) << B;
    end else begin
      assign Y = A << B;
    end
  endgenerate
endmodule

module \$mux #(parameter WIDTH = 0)(
  input [WIDTH-1:0] A, input [WIDTH-1:0] B, input S, output [WIDTH-1:0] Y
);
  localparam N = (WIDTH + 7) / 8;
  localparam WIDTHP = N * 8;
  wire [WIDTHP-1:0] Ap = A;
  wire [WIDTHP-1:0] Bp = B;
  wire [WIDTHP-1:0] Yp;
  genvar i;
  generate
    for (i = 0; i < N; i = i + 1) begin
      BL_e8_Bit_2_1_Mux u(
        .a(Ap[i*8 +: 8]), .b(Bp[i*8 +: 8]), .sel(S), .q(Yp[i*8 +: 8])
      );
    end
  endgenerate
  assign Y = Yp;
endmodule

module \$dff #(
  parameter WIDTH = 0, parameter CLK_POLARITY = 1'b1
)(input CLK, input [WIDTH-1:0] D, output reg [WIDTH-1:0] Q);
  $__areg_ #(.WIDTH(WIDTH)) u(
    .in(D), .set(CLK == CLK_POLARITY), .rst(0), .out(Q)
  );
endmodule

module \$adff #(
  parameter WIDTH = 0, parameter CLK_POLARITY = 1'b1,
  parameter ARST_POLARITY = 1'b1, parameter ARST_VALUE = 0
)(input CLK, input ARST, input [WIDTH-1:0] D, output reg [WIDTH-1:0] Q);
  generate
    if (ARST_VALUE) begin
      $warning("non-zero async reset value is not supported");
      wire _TECHMAP_FAIL_ = 1;
    end
  endgenerate

  $__areg_ #(.WIDTH(WIDTH)) u(
    .in(D), .set(CLK == CLK_POLARITY), .rst(ARST == ARST_POLARITY), .out(Q)
  );
endmodule

module \$sdff #(
  parameter WIDTH = 0, parameter CLK_POLARITY = 1'b1,
  parameter SRST_POLARITY = 1'b1, parameter SRST_VALUE = 0
)(input CLK, input SRST, input [WIDTH-1:0] D, output reg [WIDTH-1:0] Q);
  generate
    if (SRST_VALUE) begin
      $__sreg_ #(.WIDTH(WIDTH)) u(
        .in(SRST == SRST_POLARITY ? SRST_VALUE : D), .clk(CLK == CLK_POLARITY),
        .set(1), .rst(0), .out(Q)
      );
    end else begin
      $__sreg_ #(.WIDTH(WIDTH)) u(
        .in(D), .clk(CLK == CLK_POLARITY), .set(1), .rst(SRST == SRST_POLARITY),
        .out(Q)
      );
    end
  endgenerate
endmodule

module \$dffe #(
  parameter WIDTH = 0, parameter CLK_POLARITY = 1'b1,
  parameter EN_POLARITY = 1'b1
)(input CLK, input EN, input [WIDTH-1:0] D, output reg [WIDTH-1:0] Q);
  $__sreg_ #(.WIDTH(WIDTH)) u(
    .in(D), .clk(CLK == CLK_POLARITY), .set(EN == EN_POLARITY), .rst(0), .out(Q)
  );
endmodule

module \$sdffe #(
  parameter WIDTH = 0, parameter CLK_POLARITY = 1'b1,
  parameter EN_POLARITY = 1'b1, parameter SRST_POLARITY = 1'b1,
  parameter SRST_VALUE = 0
)(
  input CLK, input SRST, input EN, input [WIDTH-1:0] D, output reg [WIDTH-1:0] Q
);
  generate
    if (SRST_VALUE) begin
      $__sreg_ #(.WIDTH(WIDTH)) u(
        .in(SRST == SRST_POLARITY ? SRST_VALUE : D), .clk(CLK == CLK_POLARITY),
        .set(EN == EN_POLARITY || SRST == SRST_POLARITY), .rst(0), .out(Q)
      );
    end else begin
      $__sreg_ #(.WIDTH(WIDTH)) u(
        .in(D), .clk(CLK == CLK_POLARITY), .set(EN == EN_POLARITY),
        .rst(SRST == SRST_POLARITY), .out(Q)
      );
    end
  endgenerate
endmodule
