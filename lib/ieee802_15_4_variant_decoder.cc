/* -*- c++ -*- */
/*
 *  gr-satnogs: SatNOGS GNU Radio Out-Of-Tree Module
 *
 *  Copyright (C) 2019-2023, Libre Space Foundation <http://libre.space>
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


#include <cstdint>
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <gnuradio/io_signature.h>
#include <gnuradio/satnogs/ieee802_15_4_variant_decoder.h>
#include <gnuradio/satnogs/libfec/fec.h>
#include <gnuradio/satnogs/metadata.h>


namespace gr {
namespace satnogs {
ieee802_15_4_variant_decoder::sptr
ieee802_15_4_variant_decoder::make(const std::vector<uint8_t>& preamble,
                                   size_t preamble_threshold,
                                   const std::vector<uint8_t>& sync,
                                   size_t sync_threshold,
                                   whitening::sptr descrambler,
                                   size_t max_len)
{
    return ieee802_15_4_variant_decoder::sptr(new ieee802_15_4_variant_decoder(
        preamble, preamble_threshold, sync, sync_threshold, descrambler, max_len));
}

ieee802_15_4_variant_decoder::ieee802_15_4_variant_decoder(
    const std::vector<uint8_t>& preamble,
    size_t preamble_threshold,
    const std::vector<uint8_t>& sync,
    size_t sync_threshold,
    whitening::sptr descrambler,
    size_t max_len)
    : decoder("IEEE-802.15.4", "1.1", sizeof(uint8_t), max_len),
      d_preamble(preamble.size() * 8),
      d_preamble_shift_reg(preamble.size() * 8),
      d_preamble_len(preamble.size() * 8),
      d_preamble_thrsh(preamble_threshold),
      d_sync(sync.size() * 8),
      d_sync_shift_reg(sync.size() * 8),
      d_sync_len(sync.size() * 8),
      d_sync_thrsh(sync_threshold),
      d_descrambler(0),//descrambler
      d_var_len(0),
      d_len(max_len),
      d_length_field_len(0),
      d_state(SEARCHING),
      d_cnt(0),
      d_frame_start_idx(0)
{
    for (uint8_t b : preamble) {
        d_preamble <<= (b >> 7);
        d_preamble <<= ((b >> 6) & 0x1);
        d_preamble <<= ((b >> 5) & 0x1);
        d_preamble <<= ((b >> 4) & 0x1);
        d_preamble <<= ((b >> 3) & 0x1);
        d_preamble <<= ((b >> 2) & 0x1);
        d_preamble <<= ((b >> 1) & 0x1);
        d_preamble <<= (b & 0x1);
    }
    for (uint8_t b : sync) {
        d_sync <<= (b >> 7);
        d_sync <<= ((b >> 6) & 0x1);
        d_sync <<= ((b >> 5) & 0x1);
        d_sync <<= ((b >> 4) & 0x1);
        d_sync <<= ((b >> 3) & 0x1);
        d_sync <<= ((b >> 2) & 0x1);
        d_sync <<= ((b >> 1) & 0x1);
        d_sync <<= (b & 0x1);
    }
    /* Parameters checking */
    if (max_len == 0) {
        throw std::invalid_argument("The maximum frame size should be at least 1 byte");
    }

    if (d_sync_len < 8) {
        throw std::invalid_argument("SYNC word should be at least 8 bits");
    }

    if (d_preamble_len && d_preamble_len < 2 * d_preamble_thrsh) {
        throw std::invalid_argument("Too many error bits are allowed for the preamble."
                                    "Consider lowering the threshold");
    }

    if (d_sync_len < 2 * d_sync_thrsh) {
        throw std::invalid_argument("Too many error bits are allowed for the sync word. "
                                    "Consider lowering the threshold");
    }

    d_pdu = new uint8_t[d_len + d_length_field_len];

    reset();
}


ieee802_15_4_variant_decoder::sptr
ieee802_15_4_variant_decoder::make(const std::vector<uint8_t>& preamble,
                                   size_t preamble_threshold,
                                   const std::vector<uint8_t>& sync,
                                   size_t sync_threshold,
                                   uint8_t length_field_bytes,
                                   whitening::sptr descrambler)
{
    return ieee802_15_4_variant_decoder::sptr(
        new ieee802_15_4_variant_decoder(preamble,
                                         preamble_threshold,
                                         sync,
                                         sync_threshold,
                                         length_field_bytes,
                                         descrambler));
}

ieee802_15_4_variant_decoder::ieee802_15_4_variant_decoder(
    const std::vector<uint8_t>& preamble,
    size_t preamble_threshold,
    const std::vector<uint8_t>& sync,
    size_t sync_threshold,
    uint8_t length_field_bytes,
    whitening::sptr descrambler)
    : decoder("IEEE-802.15.4",
              "1.1",
              sizeof(uint8_t),
              ((size_t)1 << (length_field_bytes * 8))),
      d_preamble(preamble.size() * 8),
      d_preamble_shift_reg(preamble.size() * 8),
      d_preamble_len(preamble.size() * 8),
      d_preamble_thrsh(preamble_threshold),
      d_sync(sync.size() * 8),
      d_sync_shift_reg(sync.size() * 8),
      d_sync_len(sync.size() * 8),
      d_sync_thrsh(sync_threshold),
      d_descrambler(0),//descrambler
      d_var_len(1),
      d_len(d_max_frame_len),
      d_length_field_len(length_field_bytes),
      d_state(SEARCHING),
      d_cnt(0),
      d_frame_start_idx(0),
      d_max_frame_len(((size_t)1 << (length_field_bytes * 8)))
{
    for (uint8_t b : preamble) {
        d_preamble <<= (b >> 7);
        d_preamble <<= ((b >> 6) & 0x1);
        d_preamble <<= ((b >> 5) & 0x1);
        d_preamble <<= ((b >> 4) & 0x1);
        d_preamble <<= ((b >> 3) & 0x1);
        d_preamble <<= ((b >> 2) & 0x1);
        d_preamble <<= ((b >> 1) & 0x1);
        d_preamble <<= (b & 0x1);
    }
    for (uint8_t b : sync) {
        d_sync <<= (b >> 7);
        d_sync <<= ((b >> 6) & 0x1);
        d_sync <<= ((b >> 5) & 0x1);
        d_sync <<= ((b >> 4) & 0x1);
        d_sync <<= ((b >> 3) & 0x1);
        d_sync <<= ((b >> 2) & 0x1);
        d_sync <<= ((b >> 1) & 0x1);
        d_sync <<= (b & 0x1);
    }
    /* Parameters checking */
    if (d_max_frame_len == 0) {
        throw std::invalid_argument("The maximum frame size should be at least 1 byte");
    }

    if (d_sync_len < 8) {
        throw std::invalid_argument("SYNC word should be at least 8 bits");
    }

    if (d_preamble_len && d_preamble_len < 2 * d_preamble_thrsh) {
        throw std::invalid_argument("Too many error bits are allowed for the preamble."
                                    "Consider lowering the threshold");
    }

    if (d_sync_len < 2 * d_sync_thrsh) {
        throw std::invalid_argument("Too many error bits are allowed for the sync word. "
                                    "Consider lowering the threshold");
    }

    d_pdu = new uint8_t[d_len + d_length_field_len];

    reset();
}

ieee802_15_4_variant_decoder::~ieee802_15_4_variant_decoder() { delete[] d_pdu; }

decoder_status_t ieee802_15_4_variant_decoder::decode(const void* in, int len)
{
    if (d_var_len) {
        return decode_var_len(in, len);
    }
    return decode_const_len(in, len);
}

void ieee802_15_4_variant_decoder::reset()
{
    if (d_descrambler) {
        d_descrambler->reset();
    }
    d_cnt = 0;
    /* There are case that no preamble is used */
    if (d_preamble_len) {
        d_state = SEARCHING;
    } else {
        d_state = SEARCHING_SYNC;
    }
    d_preamble_shift_reg.reset();
    d_sync_shift_reg.reset();
}

decoder_status_t ieee802_15_4_variant_decoder::decode_var_len(const void* in, int len)
{
    decoder_status_t status;
    switch (d_state) {
    case SEARCHING:
        status.consumed = search_preamble((const uint8_t*)in, len);
        break;
    case SEARCHING_SYNC:
        status.consumed = search_sync((const uint8_t*)in, len);
        break;
    case DECODING_GENERIC_FRAME_LEN:
        status.consumed = decode_frame_len((const uint8_t*)in);
        break;
    case DECODING_PAYLOAD:
        decode_payload(status, (const uint8_t*)in, len);
        break;
    default:
        throw std::runtime_error("ieee802_15_4_variant_decoder: Invalid state");
    }
    incr_nitems_read(static_cast<uint64_t>(status.consumed));
    return status;
}

decoder_status_t ieee802_15_4_variant_decoder::decode_const_len(const void* in, int len)
{
    decoder_status_t status;
    switch (d_state) {
    case SEARCHING:
        status.consumed = search_preamble((const uint8_t*)in, len);
        break;
    case SEARCHING_SYNC:
        status.consumed = search_sync((const uint8_t*)in, len);
        break;
    case DECODING_PAYLOAD:
        decode_payload(status, (const uint8_t*)in, len);
        break;
    default:
        throw std::runtime_error("ieee802_15_4_variant_decoder: Invalid state");
    }
    incr_nitems_read(static_cast<uint64_t>(status.consumed));
    return status;
}

/**
 * To greatly simplify the logic, the decoder requests that the number of
 * input items should be a multiple of 8
 * @return 8
 */
size_t ieee802_15_4_variant_decoder::input_multiple() const { return 8; }

int ieee802_15_4_variant_decoder::search_preamble(const uint8_t* in, int len)
{
    for (int i = 0; i < len; i++) {
        d_preamble_shift_reg <<= in[i];
        shift_reg tmp = d_preamble_shift_reg ^ d_preamble;
        if (tmp.count() <= d_preamble_thrsh) {
            d_state = SEARCHING_SYNC;
            d_frame_start_idx = nitems_read() + i + 1;
            d_cnt = 0;
            return i + 1;
        }
    }
    return len;
}

int ieee802_15_4_variant_decoder::search_sync(const uint8_t* in, int len)
{
    for (int i = 0; i < len; i++) {
        d_sync_shift_reg <<= in[i];
        shift_reg tmp = d_sync_shift_reg ^ d_sync;
        d_cnt++;
        if (tmp.count() <= d_sync_thrsh) {
            if (d_var_len) {
                d_state = DECODING_GENERIC_FRAME_LEN;
            } else {
                d_state = DECODING_PAYLOAD;
            }
            d_cnt = 0;
            return i + 1;
        }

        /* The sync word should be available by now */
        if (d_cnt > d_preamble_len * 2 + d_sync_len + d_sync_thrsh) {
            reset();
            return i + 1;
        }
    }
    return len;
}

int ieee802_15_4_variant_decoder::decode_frame_len(const uint8_t* in)
{

    uint32_t b = 0x0;
    uint8_t* bytes = new uint8_t[d_length_field_len];
    for (size_t i = 0; i < d_length_field_len; i++) {
        uint8_t b = 0x0;
        b = in[i * 8] << 7;
        b |= in[i * 8 + 1] << 6;
        b |= in[i * 8 + 2] << 5;
        b |= in[i * 8 + 3] << 4;
        b |= in[i * 8 + 4] << 3;
        b |= in[i * 8 + 5] << 2;
        b |= in[i * 8 + 6] << 1;
        b |= in[i * 8 + 7];
        bytes[i] = b;
    }
    if (d_descrambler) {
        d_descrambler->descramble(bytes, bytes, d_length_field_len);
    }

    for (size_t i = 0; i < d_length_field_len; i++) {
        b = b << 8 | bytes[i];
    }
    d_len = b;
    d_cnt = d_length_field_len;
    d_state = DECODING_PAYLOAD;
    return 8 * d_length_field_len;
}

void ieee802_15_4_variant_decoder::decode_payload(decoder_status_t& status,
                                                  const uint8_t* in,
                                                  int len)
{
    const int s = len / 8;
    size_t flen = d_len;
    for (int i = 0; i < s; i++) {
        uint8_t b = 0x0;
        b = in[i * 8] << 7;
        b |= in[i * 8 + 1] << 6;
        b |= in[i * 8 + 2] << 5;
        b |= in[i * 8 + 3] << 4;
        b |= in[i * 8 + 4] << 3;
        b |= in[i * 8 + 5] << 2;
        b |= in[i * 8 + 6] << 1;
        b |= in[i * 8 + 7];
        d_pdu[d_cnt++] = b;
        status.consumed = (i + 1) * 8;

        if (d_cnt == flen + d_length_field_len) {

            if (d_descrambler) {
                d_descrambler->descramble(
                    d_pdu + d_length_field_len, d_pdu + d_length_field_len, flen);
            }

            metadata::add_decoder(status.data, this);
            metadata::add_time_iso8601(status.data);
            metadata::add_sample_start(status.data, d_frame_start_idx);
            metadata::add_sample_cnt(status.data,
                                     nitems_read() + (i + 1) * 8 - d_frame_start_idx);

            status.decode_success = true;
            metadata::add_pdu(status.data, d_pdu + d_length_field_len, flen);

            reset();
            return;
        }
    }
    status.consumed = s * 8;
}


} /* namespace satnogs */
} /* namespace gr */
