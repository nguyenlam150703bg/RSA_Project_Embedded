#include "fpga_rsa.h"
#include <cassert>
#include <iostream>
#include "pragmas.h"

/*void dut(hls::stream<bit32_t>& strm_in, hls::stream<bit32_t>& strm_out) {
	//Dat__
	//--- IMPORTANT ADDITIONS ---
	  // 1. Define input port as AXI Stream (connects to DMA MM2S)
	  #pragma HLS INTERFACE axis port=strm_in

	  // 2. Define output port as AXI Stream (connects to DMA S2MM)
	  #pragma HLS INTERFACE axis port=strm_out

	  // 3. Create AXI Lite control interface (allows Zynq CPU to Start/Stop the IP)
	  #pragma HLS INTERFACE s_axilite port=return bundle=CTRL
	  // ---------------------------
  RsaBignum base = read_rsa_num(strm_in);
  RsaBignum exponent = read_rsa_num(strm_in);
  RsaBignum modulus = read_rsa_num(strm_in);
  write_rsa_num(fpga_powm(base, exponent, modulus), strm_out);
}*/

// --------------------------------------------------------
// Top-Level Function (DUT)
// --------------------------------------------------------
void dut(hls::stream<axis_t>& strm_in, hls::stream<axis_t>& strm_out) { // Dat__ Changed types to axis_t
  // Dat__ Interface Pragmas
  // Dat__ 1. Define input port as AXI Stream (connects to DMA MM2S)
  #pragma HLS INTERFACE axis port=strm_in

  // Dat__ 2. Define output port as AXI Stream (connects to DMA S2MM)
  #pragma HLS INTERFACE axis port=strm_out

  // Dat__ 3. Create AXI Lite control interface (allows Zynq CPU to Start/Stop the IP)
  #pragma HLS INTERFACE s_axilite port=return bundle=CTRL
  // -----------------------------------

  RsaBignum base = read_rsa_num(strm_in);
  RsaBignum exponent = read_rsa_num(strm_in);
  RsaBignum modulus = read_rsa_num(strm_in);

  // Dat__ Compute and write result
  write_rsa_num(fpga_powm(base, exponent, modulus), strm_out);
}

/*
RsaBignum read_rsa_num(hls::stream<bit32_t>& in) {
  HLS_PRAGMA(inline);
  RsaBignum result;
READ_LOOP:
  for (int x = 0; x < MAX_BIT_LEN / BITS_PER_DIGIT; x++) {
    ap_uint<INT32S_PER_DIGIT * 32> temp;
  DIGIT_LOOP:
    for (int y = 0; y < INT32S_PER_DIGIT; y++) {
      HLS_PRAGMA(unroll);
      temp(32 * y + 31, 32 * y) = in.read();
    }
    result.set_block(x, temp);
  }
  return result;
}*/

// --------------------------------------------------------
// Function: Read RSA Number
// Dat__ Updated to read from AXI Stream (axis_t) instead of raw 32-bit
// --------------------------------------------------------
RsaBignum read_rsa_num(hls::stream<axis_t>& in) { // Dat__ Changed input type to axis_t
  HLS_PRAGMA(inline);
  RsaBignum result;
READ_LOOP:
  for (int x = 0; x < MAX_BIT_LEN / BITS_PER_DIGIT; x++) {
    ap_uint<INT32S_PER_DIGIT * 32> temp;
  DIGIT_LOOP:
    for (int y = 0; y < INT32S_PER_DIGIT; y++) {
      HLS_PRAGMA(unroll);

      // Dat__ Read packet from stream
      axis_t packet = in.read();

      // Dat__ Extract only the data part for calculation
      temp(32 * y + 31, 32 * y) = packet.data;
    }
    result.set_block(x, temp);
  }
  return result;
}

/*void write_rsa_num(RsaBignum num, hls::stream<bit32_t>& out) {
  HLS_PRAGMA(inline);
WRITE_LOOP:
  for (int x = 0; x < MAX_BIT_LEN / BITS_PER_DIGIT; x++) {
  DIGIT_LOOP:
    for (int y = 0; y < INT32S_PER_DIGIT; y++) {
      out.write(num.block(x)(32 * y + 31, 32 * y));
    }
  }
}*/

// --------------------------------------------------------
// Function: Write RSA Number
// Dat__ Updated to write AXI Stream packets and handle TLAST signal
// --------------------------------------------------------
void write_rsa_num(RsaBignum num, hls::stream<axis_t>& out) { // Dat__ Changed output type to axis_t
  HLS_PRAGMA(inline);

  // Dat__ Calculate total number of 32-bit packets to be sent
  // Dat__ This is required to know when to assert TLAST (End of Packet)
  const int TOTAL_PACKETS = (MAX_BIT_LEN / BITS_PER_DIGIT) * INT32S_PER_DIGIT;
  int packet_count = 0;

WRITE_LOOP:
  for (int x = 0; x < MAX_BIT_LEN / BITS_PER_DIGIT; x++) {
  DIGIT_LOOP:
    for (int y = 0; y < INT32S_PER_DIGIT; y++) {

      // Dat__ Create a standard AXI packet
      axis_t packet;

      // Dat__ Assign data
      packet.data = num.block(x)(32 * y + 31, 32 * y);

      // Dat__ Configure side-channel signals (Mandatory for AXI Stream)
      packet.keep = 0xF; // Dat__ 0xF = 1111 (binary) -> Keep all 4 bytes
      packet.strb = 0xF;
      packet.user = 0;
      packet.id   = 0;
      packet.dest = 0;

      // Dat__ TLAST Logic: Check if this is the last packet
      packet_count++;
      if (packet_count == TOTAL_PACKETS) {
          packet.last = 1; // Dat__ Assert TLAST for the final packet
      } else {
          packet.last = 0;
      }

      // Dat__ Write packet to output stream
      out.write(packet);
    }
  }
}

RsaBignum fpga_powm(RsaBignum base, RsaBignum exponent, RsaBignum modulus) {
  HLS_PRAGMA(inline);
  RsaBignum result(1);

  if (modulus == result) {
    return RsaBignum(0);
  }

  RsaBignum b(base);
  RsaBignum e(exponent);
  RsaBignum m(modulus);
  RsaBignum zero(0);

  b = b % m;
POWM_LOOP:
  for (int i = 0; i < MAX_BIT_LEN; i++) {
    if (e > zero) {
      if (e[0] == 1) {
        result = (result * b) % m;
      }
      e.rshift_safe(1);
      b = (b * b) % m;
    }
  }
  return result;
}
