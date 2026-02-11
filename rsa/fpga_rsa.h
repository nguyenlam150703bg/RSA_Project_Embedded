#pragma once

// Dat__ Include necessary headers for AXI Stream
#include "ap_axi_sdata.h"
#include "hls_stream.h"
#include "ap_int.h"

// Dat__ Include existing headers
#include "big_ap_int.h"
#include "bignum.h"
#include "rsa_config.h"

// The Xilinx LogiCORE IP Multiplier only works for up to 64 bits...
// https://www.xilinx.com/support/documentation/ip_documentation/mult_gen/v12_0/pg108-mult-gen.pdf
const int BITS_PER_DIGIT = 64;
const int INT32S_PER_DIGIT = BITS_PER_DIGIT / 32;
typedef Bignum<2 * MAX_BIT_LEN / BITS_PER_DIGIT, BITS_PER_DIGIT> RsaBignum;

////typedef ap_uint<32> bit32_t;
//
//void dut(hls::stream<bit32_t>& strm_in, hls::stream<bit32_t>& strm_out);
//
//RsaBignum read_rsa_num(hls::stream<bit32_t>& in);
//void write_rsa_num(RsaBignum num, hls::stream<bit32_t>& out);


// Dat__ Fix: Keep bit32_t definition if other files need it,
// even though we are moving to axis_t
typedef ap_uint<32> bit32_t;

// Dat__ Define AXI Stream packet type (Standard definition)
// ap_axiu<DataWidth, UserWidth, IDWidth, DestWidth>
typedef ap_axiu<32, 0, 0, 0> axis_t;

// Dat__ Update Prototypes to use axis_t
void dut(hls::stream<axis_t>& strm_in, hls::stream<axis_t>& strm_out);

// Dat__ Helper functions using axis_t
RsaBignum read_rsa_num(hls::stream<axis_t>& in);
void write_rsa_num(RsaBignum num, hls::stream<axis_t>& out);

RsaBignum fpga_powm(RsaBignum base, RsaBignum exponent, RsaBignum modulus);
