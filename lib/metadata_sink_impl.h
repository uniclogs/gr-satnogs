/* -*- c++ -*- */
/*
 * gr-satnogs: SatNOGS GNU Radio Out-Of-Tree Module
 *
 *  Copyright (C) 2020, Libre Space Foundation <http://librespacefoundation.org/>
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

#ifndef INCLUDED_SATNOGS_METADATA_SINK_IMPL_H
#define INCLUDED_SATNOGS_METADATA_SINK_IMPL_H

#include <satnogs/metadata_sink.h>
#include <gnuradio/blocks/file_sink_base.h>
#include <chrono>
#include <fstream>

namespace gr {
namespace satnogs {

class metadata_sink_impl : public metadata_sink,
  public gr::blocks::file_sink_base {
private:
  /**
   * The different values for iq sink status
   */
  typedef enum {
    IQ_SINK_STATUS_NULL = 0, //!< IQ_SINK_STATUS_NULL IQ sink block behaves just like a null sink
    IQ_SINK_STATUS_ACTIVE = 1, //!< IQ_SINK_STATUS_ACTIVE IQ sink block is active
  } metadata_sink_status_t;

  metadata_sink_status_t d_status;
  size_t d_num_points;
  float d_scale;
  int16_t *d_out;
  bool d_enable_metafile;
  std::string d_filename;
  metadata::metadata_sptr d_metadata;

  void
  handle_msg(pmt::pmt_t m);

public:
  metadata_sink_impl(const float scale, std::string filename, bool append,
                     const int status, const bool enable_metafile);
  ~metadata_sink_impl();

  void instantiate_metadata(metadata::metadata_sptr meta);

  bool stop();

  int
  work(int noutput_items, gr_vector_const_void_star &input_items,
       gr_vector_void_star &output_items);
};

} // namespace satnogs
} // namespace gr

#endif /* INCLUDED_SATNOGS_IQ_SINK_IMPL_H */

