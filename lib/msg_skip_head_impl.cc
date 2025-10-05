/* -*- c++ -*- */
/*
 * gr-satnogs: SatNOGS GNU Radio Out-Of-Tree Module
 *
 *  Copyright (C) 2020,2022 Libre Space Foundation <http://libre.space/>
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

#include "msg_skip_head_impl.h"
#include <gnuradio/satnogs/metadata.h>
#include <CRC.h>
#include <pmt/pmt.h>
#include <cstdint>
#include <cstring>

namespace gr {
namespace satnogs {

/**
 * Creates the BER calculator block
 * @param frame_size the frame size
 * @param nframes the number of frames to send for the test. If set to 0 the
 * test continues until the user terminates the flowgraph
 * @param skip skip the given number frames at the start of the experiment.
 * Useful to deal with buffering and alignment issues
 * @return shared pointer to a BER calculator block
 */
msg_skip_head::sptr msg_skip_head::make(size_t header_len)
{
    return gnuradio::get_initial_sptr(new msg_skip_head_impl(header_len));
}

msg_skip_head_impl::msg_skip_head_impl(size_t header_len)
    : gr::block("msg_skip_head",
                gr::io_signature::make(0, 0, 0),
                gr::io_signature::make(0, 0, 0)),
      m_header_len(header_len)
{
    message_port_register_in(pmt::mp("in"));
    message_port_register_out(pmt::mp("out"));

    set_msg_handler(pmt::mp("in"), [this](pmt::pmt_t msg) { this->skip_head(msg); });
}

msg_skip_head_impl::~msg_skip_head_impl() {}

void msg_skip_head_impl::skip_head(pmt::pmt_t msg)
{
    std::vector<uint8_t> pdu = pmt::u8vector_elements(pmt::cdr(msg));
    std::vector<uint8_t> new_pdu;
    if (m_header_len > pdu.size()) {
        m_header_len = 0;
    }

    new_pdu = std::vector<uint8_t>(pdu.begin() + m_header_len, pdu.end());

    message_port_pub(
        pmt::mp("out"),
        pmt::cons(pmt::car(msg), pmt::init_u8vector(new_pdu.size(), new_pdu)));
}

} /* namespace satnogs */
} /* namespace gr */
