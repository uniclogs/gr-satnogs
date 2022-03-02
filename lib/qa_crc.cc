/* -*- c++ -*- */
/*
 * gr-satnogs: SatNOGS GNU Radio Out-Of-Tree Module
 *
 *  Copyright (C) 2022 Libre Space Foundation <http://libre.space/>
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

#include <gnuradio/attributes.h>
#include <boost/test/unit_test.hpp>
#include <random>

#define CRCPP_INCLUDE_ESOTERIC_CRC_DEFINITIONS 1
#define CRCPP_USE_CPP11 1

#include <CRC.h>
#include <boost/format.hpp>

namespace gr::satnogs {

BOOST_AUTO_TEST_CASE(crcpp_compat)
{
    std::vector<uint8_t> data_in = {
        'H', 'E', 'L', 'L', 'O', ' ', 'W', 'O', 'R', 'L', 'D'
    };

    auto crc32_c = CRC::Calculate(data_in.data(), data_in.size(), CRC::CRC_32_C());
    auto crc16_x25 = CRC::Calculate(data_in.data(), data_in.size(), CRC::CRC_16_X25());
    auto crc16_xmodem =
        CRC::Calculate(data_in.data(), data_in.size(), CRC::CRC_16_XMODEM());
    auto crc16_cms = CRC::Calculate(data_in.data(), data_in.size(), CRC::CRC_16_CMS());

    /* This was assumed wrongly as CRC16-AUG. The original does not XOR the output */
    const CRC::Parameters<crcpp_uint16, 16> wrong_aug_ccitt = {
        0x1021, 0x1D0F, 0xFFFF, false, false
    };
    auto crc16_aug_xored =
        CRC::Calculate(data_in.data(), data_in.size(), wrong_aug_ccitt);

    /* Check compatibility with the old gr-satnogs crc functions */
    const uint32_t old_crc32_c = 0xc481333f;
    const uint32_t old_crc16_ax25 = 0x2cbb;
    const uint32_t old_crc16_ccitt = 0x8149;
    const uint32_t old_crc16_ibm = 0x3ecf;
    const uint32_t old_crc16_aug = 0x56ba;

    BOOST_REQUIRE_EQUAL(crc32_c, old_crc32_c);
    BOOST_REQUIRE_EQUAL(crc16_x25, old_crc16_ax25);
    BOOST_REQUIRE_EQUAL(crc16_xmodem, old_crc16_ccitt);
    BOOST_REQUIRE_EQUAL(crc16_cms, old_crc16_ibm);
    BOOST_REQUIRE_EQUAL(crc16_aug_xored, old_crc16_aug);
}

} // namespace gr::satnogs