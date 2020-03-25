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

#ifndef INCLUDE_SATNOGS_SIGMF_METADATA_IMPL_H
#define INCLUDE_SATNOGS_SIGMF_METADATA_IMPL_H

#include <satnogs/sigmf_metadata.h>
#include <libsigmf/sigmf.h>
#include <libsigmf/sigmf_antenna_generated.h>
#include <libsigmf/sigmf_satnogs_generated.h>

namespace gr {
namespace satnogs {

/*!
 * \brief <+description+>
 *
 */
class SATNOGS_API sigmf_metadata_impl : public sigmf_metadata {
public:
  sigmf_metadata_impl(std::string datatype, double sample_rate,
                      std::string version, std::string sha512, uint32_t offset,
                      std::string description, std::string author,
                      std::string meta_doi, std::string data_doi,
                      std::string recorder, std::string license,
                      std::string hw, std::string antenna_model, std::string antenna_type,
                      std::string antenna_version, float antenna_gain,
                      bool antenna_steerable, uint64_t decoder_phase,
                      double decoder_resampling_ratio);

  ~sigmf_metadata_impl();

  metadata::metadata_sptr
  make(std::string datatype, double sample_rate,
       std::string version, std::string sha512, uint32_t offset,
       std::string description, std::string author,
       std::string meta_doi, std::string data_doi,
       std::string recorder, std::string license,
       std::string hw, std::string antenna_model, std::string antenna_type,
       std::string antenna_version, float antenna_gain,
       bool antenna_steerable, uint64_t decoder_phase,
       double decoder_resampling_ratio);

  void
  translate_satnogs_metadata(pmt::pmt_t &m);

  void
  export_metadata(const std::string &filename);

  void
  set_global_datatype(std::string datatype);

  void
  set_global_sample_rate(double sample_rate);

  void
  set_global_version(std::string version);

  void
  set_global_sha512(std::string sha512);

  void
  set_global_offset(uint32_t offset);

  void
  set_global_description(std::string description);

  void
  set_global_author(std::string author);

  void
  set_global_meta_doi(std::string meta_doi);

  void
  set_global_data_doi(std::string data_doi);

  void
  set_global_recorder(std::string recorder);

  void
  set_global_license(std::string license);

  void
  set_global_hw(std::string hw);

  std::string
  get_global_datatype();

  double
  get_global_sample_rate();

  std::string
  get_global_version();

  std::string
  get_global_sha512();

  uint32_t
  get_global_offset();

  std::string
  get_global_description();

  std::string
  get_global_author();

  std::string
  get_global_meta_doi();

  std::string
  get_global_data_doi();

  std::string
  get_global_recorder();

  std::string
  get_global_license();

  std::string
  get_global_hw();

  void
  append_capture_segment(uint64_t sample_start);

  void
  append_capture_segment(uint64_t sample_start, uint64_t global_index,
                         double frequency, std::string datetime);

  void
  append_capture_segment(std::string capture_json);

  void
  set_capture_global_index(uint64_t sample_start, uint64_t global_index);

  void
  set_capture_frequency(uint64_t sample_start, double frequency);

  void
  set_capture_datetime(uint64_t sample_start, std::string datetime);

  uint64_t
  get_capture_global_index(uint64_t sample_start);

  double
  get_capture_frequency(uint64_t sample_start);

  std::string
  get_capture_datetime(uint64_t sample_start);

  void
  append_annotation_segment(uint64_t sample_start, uint64_t sample_count);

  void
  append_annotation_segment(uint64_t sample_start, uint64_t sample_count,
                            std::string generator, std::string comment,
                            double freq_lower_edge,
                            double freq_upper_edge);

  void
  append_annotation_segment(std::string annotation_json);

  void
  parse_json(std::string filename);

  sigmf::Global<core::DescrT, antenna::DescrT, satNOGS::DescrT> &
  get_sigmf_global_segment();

  sigmf::SigMFVector<sigmf::Capture<core::DescrT>> &
      get_sigmf_captures_segment();

  sigmf::SigMFVector<sigmf::Annotation<core::DescrT, antenna::DescrT, satNOGS::DescrT> >
  &
  get_sigmf_annotations_segment();

  sigmf::SigMF <
  sigmf::Global<core::DescrT, antenna::DescrT, satNOGS::DescrT>,
        sigmf::Capture<core::DescrT>,
        sigmf::Annotation<core::DescrT, antenna::DescrT, satNOGS::DescrT> > &
        get_sigmf();

private:

  sigmf::SigMF <
  sigmf::Global<core::DescrT, antenna::DescrT, satNOGS::DescrT>,
        sigmf::Capture<core::DescrT>,
        sigmf::Annotation<core::DescrT, antenna::DescrT, satNOGS::DescrT> > d_sigmf;

  std::string d_metafile_name;
  std::string d_metadata_name;
  std::string d_tar_name;

  void
  initialize_global(std::string datatype, double sample_rate,
                    std::string version, std::string sha512,
                    uint32_t offset, std::string description,
                    std::string author, std::string meta_doi,
                    std::string data_doi, std::string recorder,
                    std::string license, std::string hw,
                    std::string antenna_model, std::string antenna_type,
                    std::string antenna_version, float antenna_gain,
                    bool antenna_steerable, uint64_t decoder_phase,
                    double decoder_resampling_ratio);

  void
  create_archive(const std::string tar_filename, const std::string metafile,
                 const std::string metadata);

  void
  generate_filenames(const std::string *filename);

};

} // namespace satnogs
} // namespace gr

#endif /* INCLUDE_SATNOGS_SIGMF_METADATA_IMPL_H */

