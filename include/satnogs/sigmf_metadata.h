/* -*- c++ -*- */
/*
 * gr-satnogs: SatNOGS GNU Radio Out-Of-Tree Module
 *
 *  Copyright (C) 2019, Libre Space Foundation <http://libre.space>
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

#ifndef INCLUDE_SATNOGS_SIGMF_METADATA_H
#define INCLUDE_SATNOGS_SIGMF_METADATA_H

#include <satnogs/api.h>
#include <pmt/pmt.h>
#include <satnogs/metadata.h>

namespace gr {
namespace satnogs {

/*!
 * The sigMF implementation of gr-satnogs metadata
 */
class SATNOGS_API sigmf_metadata : public metadata {
public:

  virtual ~sigmf_metadata() {};

  static metadata::metadata_sptr
  make(std::string datatype, double sample_rate,
       std::string version, std::string sha512, uint32_t offset,
       std::string description, std::string author,
       std::string meta_doi, std::string data_doi,
       std::string recorder, std::string license,
       std::string hw, std::string antenna_model, std::string antenna_type,
       std::string antenna_version, float antenna_gain,
       bool antenna_steerable, uint64_t decoder_phase,
       double decoder_resampling_ratio);

  virtual void
  translate_satnogs_metadata(pmt::pmt_t &m) = 0;

  virtual void
  export_metadata(const std::string &filename) = 0;

};

} // namespace satnogs
} // namespace gr

#endif /* INCLUDE_SATNOGS_SIGMF_METADATA_H */

