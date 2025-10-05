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

#ifndef LIB_MSG_SKIP_HEAD_IMPL_H_
#define LIB_MSG_SKIP_HEAD_IMPL_H_

#include <gnuradio/satnogs/msg_skip_head.h>
#include <cstdint>

namespace gr {
namespace satnogs {

class msg_skip_head_impl : public msg_skip_head
{
public:
    msg_skip_head_impl(size_t header_len);

    ~msg_skip_head_impl();

    void skip_head(pmt::pmt_t msg);

private:
    size_t m_header_len;
};

} /* namespace satnogs */
} /* namespace gr */

#endif /* LIB_MSG_SKIP_HEAD_IMPL_H_ */
