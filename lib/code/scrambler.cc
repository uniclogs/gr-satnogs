/* -*- c++ -*- */
/*
 * gr-satnogs: SatNOGS GNU Radio Out-Of-Tree Module
 *
 *  Copyright (C) 2022, 2024 Libre Space Foundation <http://libre.space/>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

//#include <gnuradio/fec/rs.h>
#include <gnuradio/satnogs/code/scrambler.h>
#include <gnuradio/satnogs/utils.h>
//#include <type_traits>

namespace gr {
namespace satnogs {
namespace code {

int scrambler::base_unique_id = 1;


fec::generic_encoder::sptr scrambler::make(uint32_t mask, uint32_t seed, uint32_t order, bool msb, bool self_sync)
{
    return generic_encoder::sptr(new scrambler(mask, seed, order, msb, self_sync));
}

/**
 * CCSDS compliant data scrambler
 * @param msb set to true to start the scrambling/descrambling from the
 * most significant bit of each byte
 * @return shared pointer to a CCSDS compliant scrambler/descrambler
 */
scrambler::sptr scrambler::make_ccsds(bool msb) { return make(0xA9, 0xFF, 7, msb); }

/**
 * HDLC/AX.25 compliant G3RUH self synchronizing data scrambler
 * @param msb set to true to start the scrambling/descrambling from the
 * most significant bit of each byte
 * @return shared pointer to an G3RUH scrambler/descrambler
 */
scrambler::sptr scrambler::make_g3ruh(bool msb) { return make(0x21, 0x0, 16, msb, true); }

/**
 * A convenient wrapper to support no-scrambling. This maybe beneficial for
 * encoders/decoders that do not want to complicate their logic based on the presence or
 * absence of a scrambler
 * @return shared pointer to a dummy scrambler/descrambler
 */
scrambler::sptr scrambler::make_none() { return make(0x0, 0x0, 16, true); }

scrambler::scrambler(
    uint32_t mask, uint32_t seed, uint32_t order, bool msb, bool self_sync)
    : fec::generic_encoder("SCRAMBLER"),
      d_msb(msb),
      d_self_sync(self_sync),
      d_lfsr(mask, seed, order),
      d_id(0)
{
    d_id = base_unique_id++;
    //set_frame_size(m_max_in_frame_len); TODO

}

scrambler::~scrambler() {}

int scrambler::unique_id() { return d_id; }

/*!
 * Returns the coding rate of this encoder. Due to virtual fill this method returns
 * the lowest possible coding rate
 */
double scrambler::rate()
{
    return 1.0;
}

/**
 * Resets the scrambler (or the descrambler) to the initial stage and
 * the initial seed.
 */
void scrambler::reset() { d_lfsr.reset(); }

int scrambler::get_input_size() { return m_frame_len/8; }

int scrambler::get_output_size() { return m_frame_len; }

const char* scrambler::get_input_conversion() { return "pack"; }

const char* scrambler::get_output_conversion() { return "packed_bits"; }

bool scrambler::set_frame_size(unsigned int frame_size)
{

    m_frame_len = frame_size;
    return true;
}

void scrambler::generic_work(fec_input_buffer_type inbuffer, void* outbuffer)
{

    size_t len = m_frame_len/8;
    uint8_t* in = (uint8_t *) inbuffer;
    uint8_t* d_packed_buffer = new uint8_t[len];

    uint8_t* out = (uint8_t *) outbuffer;
    //std::cout << "len is" << len<< std::endl;
    if (d_msb) {
        if (d_self_sync) {
            for (size_t i = 0; i < len; i++) {
                uint8_t b;
                b = d_lfsr.next_bit_scramble(in[i] >> 7) << 7;
                b |= d_lfsr.next_bit_scramble((in[i] >> 6) & 0x1) << 6;
                b |= d_lfsr.next_bit_scramble((in[i] >> 5) & 0x1) << 5;
                b |= d_lfsr.next_bit_scramble((in[i] >> 4) & 0x1) << 4;
                b |= d_lfsr.next_bit_scramble((in[i] >> 3) & 0x1) << 3;
                b |= d_lfsr.next_bit_scramble((in[i] >> 2) & 0x1) << 2;
                b |= d_lfsr.next_bit_scramble((in[i] >> 1) & 0x1) << 1;
                b |= d_lfsr.next_bit_scramble(in[i] & 0x1);
                d_packed_buffer[i] = b;
            }
        } else {
            for (size_t i = 0; i < len; i++) {
                uint8_t b;
                b = d_lfsr.next_bit() << 7;
                b |= d_lfsr.next_bit() << 6;
                b |= d_lfsr.next_bit() << 5;
                b |= d_lfsr.next_bit() << 4;
                b |= d_lfsr.next_bit() << 3;
                b |= d_lfsr.next_bit() << 2;
                b |= d_lfsr.next_bit() << 1;
                b |= d_lfsr.next_bit();
                d_packed_buffer[i] = in[i] ^ b;
            }
        }
    } else {
        if (d_self_sync) {
            for (size_t i = 0; i < len; i++) {
                uint8_t b;
                b = d_lfsr.next_bit_scramble(in[i] & 0x1);
                b |= d_lfsr.next_bit_scramble((in[i] >> 1) & 0x1) << 1;
                b |= d_lfsr.next_bit_scramble((in[i] >> 2) & 0x1) << 2;
                b |= d_lfsr.next_bit_scramble((in[i] >> 3) & 0x1) << 3;
                b |= d_lfsr.next_bit_scramble((in[i] >> 4) & 0x1) << 4;
                b |= d_lfsr.next_bit_scramble((in[i] >> 5) & 0x1) << 5;
                b |= d_lfsr.next_bit_scramble((in[i] >> 6) & 0x1) << 6;
                b |= d_lfsr.next_bit_scramble((in[i] >> 7) & 0x1) << 7;
                d_packed_buffer[i] = b;
            }
        } else {
            for (size_t i = 0; i < len; i++) {
                uint8_t b;
                b = d_lfsr.next_bit();
                b |= d_lfsr.next_bit() << 1;
                b |= d_lfsr.next_bit() << 2;
                b |= d_lfsr.next_bit() << 3;
                b |= d_lfsr.next_bit() << 4;
                b |= d_lfsr.next_bit() << 5;
                b |= d_lfsr.next_bit() << 6;
                b |= d_lfsr.next_bit() << 7;
                d_packed_buffer[i] = in[i] ^ b;
            }
        }
    }
    packed_to_unpacked(out, d_packed_buffer, len);
    reset();


}


} // namespace code
} // namespace satnogs
} // namespace gr
