/* -*- c++ -*- */
/*
 *  gr-satnogs: SatNOGS GNU Radio Out-Of-Tree Module
 *
 *  Copyright (C) 2021-2023, Libre Space Foundation <http://libre.space>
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
 *
 *  SPDX-License-Identifier: GNU General Public License v3.0 or later
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <gnuradio/satnogs/ax100_mode6_encoder.h>
#include <gnuradio/satnogs/libfec/fec.h>

namespace gr {
namespace satnogs {

ax100_mode6_encoder::sptr ax100_mode6_encoder::make(size_t preamble_len,
                                                    size_t postamble_len,
                                                    whitening::sptr scrambler,
                                                    bool scramble,
                                                    bool nrzi,
                                                    crc::type crc)
{
    return ax100_mode6_encoder::sptr(new ax100_mode6_encoder(
        preamble_len, postamble_len, scrambler, scramble, nrzi, crc));
}

ax100_mode6_encoder::ax100_mode6_encoder(size_t preamble_len,
                                         size_t postamble_len,
                                         whitening::sptr scrambler,
                                         bool scramble,
                                         bool nrzi,
                                         crc::type crc)
    : d_max_frame_len(255),
      d_ax25("GND", 0x60, "GND", 0x61, preamble_len, postamble_len, scramble, nrzi),
      d_scrambler(scrambler),
      d_crc(crc),
      d_pdu(new uint8_t[d_max_frame_len + crc::size(d_crc) + 32])
{
    switch (d_crc) {
    case crc::type::NONE:
    case crc::type::CRC32_C:
        break;
    default:
        throw std::invalid_argument("ax100_mode6_encoder: Invalid CRC");
    }
}

ax100_mode6_encoder::~ax100_mode6_encoder() { delete[] d_pdu; }

pmt::pmt_t ax100_mode6_encoder::encode(pmt::pmt_t msg)
{
    pmt::pmt_t b;
    if (pmt::is_blob(msg)) {
        b = msg;
    } else if (pmt::is_pair(msg)) {
        b = pmt::cdr(msg);
    } else {
        throw std::runtime_error("ax100_mode6_encoder: received a malformed pdu message");
    }

    size_t pdu_len(0);
    const uint8_t* pdu = (const uint8_t*)pmt::uniform_vector_elements(b, pdu_len);
    if (pdu_len > d_max_frame_len) {
        throw std::runtime_error("ax100_mode6_encoder: PDU received has a size larger "
                                 "than the maximum allowed");
    }

    std::copy(pdu, pdu + pdu_len, d_pdu);
    pdu_len += crc::append(d_crc, d_pdu + pdu_len, d_pdu, pdu_len);

    // RS encoding
    uint8_t parity[32] = { 0x00 };
    encode_rs_8(d_pdu, parity, 223 - pdu_len);
    std::copy(parity, parity + 32, d_pdu + pdu_len);

    // Scramble
    if (d_scrambler) {
        d_scrambler->reset();
        d_scrambler->scramble(d_pdu, d_pdu, pdu_len + 32);
    }

    pmt::pmt_t vecpmt(pmt::make_blob(d_pdu, pdu_len + 32));
    pmt::pmt_t res(pmt::cons(pmt::PMT_NIL, vecpmt));

    // Return the AX.25 encoding msg
    return d_ax25.encode(res);
}

} /* namespace satnogs */
} /* namespace gr */
