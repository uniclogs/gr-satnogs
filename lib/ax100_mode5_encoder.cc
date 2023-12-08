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

#include <gnuradio/satnogs/ax100_mode5_encoder.h>
#include <gnuradio/satnogs/golay24.h>
#include <gnuradio/satnogs/libfec/fec.h>

namespace gr {
namespace satnogs {

ax100_mode5_encoder::sptr ax100_mode5_encoder::make(const std::vector<uint8_t>& preamble,
                                                    const std::vector<uint8_t>& sync,
                                                    crc::type crc,
                                                    bool enable_rs)
{
    return ax100_mode5_encoder::sptr(
        new ax100_mode5_encoder(preamble, sync, crc, enable_rs));
}

ax100_mode5_encoder::ax100_mode5_encoder(const std::vector<uint8_t>& preamble,
                                         const std::vector<uint8_t>& sync,
                                         crc::type crc,
                                         bool enable_rs)
    : d_crc(crc), d_rs(enable_rs)
{
    if (sync.size() * 8 < 8) {
        throw std::invalid_argument("SYNC word should be at least 8 bits");
    }

    d_pdu = new uint8_t[preamble.size() + sync.size() + 3 + 1024 + 4];

    std::copy(preamble.begin(), preamble.end(), d_pdu);
    std::copy(sync.begin(), sync.end(), d_pdu + preamble.size());

    d_payload_start = preamble.size() + sync.size();
}

ax100_mode5_encoder::~ax100_mode5_encoder() { delete[] d_pdu; }

pmt::pmt_t ax100_mode5_encoder::encode(pmt::pmt_t msg)
{
    pmt::pmt_t b;
    if (pmt::is_blob(msg)) {
        b = msg;
    } else if (pmt::is_pair(msg)) {
        b = pmt::cdr(msg);
    } else {
        throw std::runtime_error("ax100_mode5_encoder: received a malformed pdu message");
    }

    size_t pdu_len(0);
    const uint8_t* pdu = (const uint8_t*)pmt::uniform_vector_elements(b, pdu_len);
    if (pdu_len > 1024) {
        throw std::runtime_error("ax100_mode5_encoder: PDU received has a size larger "
                                 "than the maximum allowed");
    }

    size_t step = d_rs ? 32 : 0;
    golay24 g = golay24();
    uint32_t enc_len = g.encode12((uint16_t)(pdu_len + step + crc::size(d_crc)), false);

    /* Append the encoded length field */
    d_pdu[d_payload_start] = enc_len >> 16;
    d_pdu[d_payload_start + 1] = enc_len >> 8;
    d_pdu[d_payload_start + 2] = enc_len;

    if (d_rs) {
        // RS encoding
        uint8_t payload[pdu_len];
        uint8_t parity[32] = { 0x00 };

        std::copy(pdu, pdu + pdu_len, payload);

        encode_rs_8(payload, parity, 223 - pdu_len);
        std::copy(payload, payload + pdu_len, d_pdu + d_payload_start + 3);
        std::copy(parity, parity + 32, d_pdu + d_payload_start + 3 + pdu_len);
    } else {
        std::copy(pdu, pdu + pdu_len, d_pdu + d_payload_start + 3);
    }
    step +=
        crc::append(d_crc, d_pdu + d_payload_start + 3 + pdu_len + step, pdu, pdu_len);

    pmt::pmt_t vecpmt(pmt::make_blob(d_pdu, d_payload_start + 3 + pdu_len + step));
    pmt::pmt_t res(pmt::cons(pmt::PMT_NIL, vecpmt));
    return res;
}

} /* namespace satnogs */
} /* namespace gr */
