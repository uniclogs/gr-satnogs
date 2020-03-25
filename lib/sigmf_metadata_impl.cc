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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

extern "C" {
#include <libtar.h>
}

#include <fstream>
#include <string>
#include <gnuradio/io_signature.h>
#include <satnogs/base64.h>
#include "sigmf_metadata_impl.h"

namespace gr {
namespace satnogs {

metadata::metadata_sptr
sigmf_metadata::make(std::string datatype, double sample_rate,
                     std::string version, std::string sha512,
                     uint32_t offset, std::string description,
                     std::string author, std::string meta_doi,
                     std::string data_doi, std::string recorder,
                     std::string license, std::string hw,
                     std::string antenna_model, std::string antenna_type,
                     std::string antenna_version, float antenna_gain,
                     bool antenna_steerable, uint64_t decoder_phase,
                     double decoder_resampling_ratio)
{
  return metadata::metadata_sptr(
           new sigmf_metadata_impl(datatype, sample_rate, version, sha512, offset,
                                   description, author, meta_doi, data_doi, recorder,
                                   license, hw, antenna_model, antenna_type, antenna_version,
                                   antenna_gain, antenna_steerable, decoder_phase,
                                   decoder_resampling_ratio));
}

sigmf_metadata_impl::sigmf_metadata_impl(std::string datatype,
    double sample_rate,
    std::string version, std::string sha512,
    uint32_t offset, std::string description,
    std::string author, std::string meta_doi,
    std::string data_doi, std::string recorder,
    std::string license, std::string hw,
    std::string antenna_model, std::string antenna_type,
    std::string antenna_version, float antenna_gain,
    bool antenna_steerable, uint64_t decoder_phase, double decoder_resampling_ratio)
{
  initialize_global(datatype, sample_rate, version, sha512, offset,
                    description, author, meta_doi, data_doi, recorder,
                    license, hw, antenna_model, antenna_type, antenna_version,
                    antenna_gain, antenna_steerable, decoder_phase, decoder_resampling_ratio);
}

sigmf_metadata_impl::~sigmf_metadata_impl()
{
}

void
sigmf_metadata_impl::translate_satnogs_metadata(pmt::pmt_t &m)
{
  auto new_annotation = sigmf::Annotation<core::DescrT, antenna::DescrT,
       satNOGS::DescrT> ();
  auto new_capture = sigmf::Capture<core::DescrT> ();

  pmt::pmt_t v;

  v = pmt::dict_ref(m, pmt::mp(value(SATNOGS_STATION_ID)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    d_sigmf.global.access<satNOGS::GlobalT> ().station_id =
      pmt::to_uint64(v);
  }

  v = pmt::dict_ref(m, pmt::mp(value(SATNOGS_OBSERVATION_ID)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    d_sigmf.global.access<satNOGS::GlobalT> ().observation_id =
      pmt::to_uint64(v);
  }

  v = pmt::dict_ref(m, pmt::mp(value(SATNOGS_NETWORK_URL)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    d_sigmf.global.access<satNOGS::GlobalT> ().network_url =
      pmt::symbol_to_string(v);
  }

  v = pmt::dict_ref(m, pmt::mp(value(TLE)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    d_sigmf.global.access<satNOGS::GlobalT> ().tle =
      pmt::symbol_to_string(v);
  }

  v = pmt::dict_ref(m, pmt::mp(value(SATELLITE_TRANSMITTER)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    d_sigmf.global.access<satNOGS::GlobalT> ().transmitter =
      pmt::symbol_to_string(v);
  }

  v = pmt::dict_ref(m, pmt::mp(value(SATELLITE_ENCODING)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    d_sigmf.global.access<satNOGS::GlobalT> ().encoding =
      pmt::symbol_to_string(v);
  }

  v = pmt::dict_ref(m, pmt::mp(value(SATNOGS_CLIENT_VERSION)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    d_sigmf.global.access<satNOGS::GlobalT> ().client_version =
      pmt::symbol_to_string(v);
  }

  v = pmt::dict_ref(m, pmt::mp(value(OBSERVATION_TIMEFRAME)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    d_sigmf.global.access<satNOGS::GlobalT> ().observation_timeframe =
      pmt::symbol_to_string(v);
  }

  v = pmt::dict_ref(m, pmt::mp(value(DECODER_PHASE)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    d_sigmf.global.access<satNOGS::GlobalT> ().decoder_phase =
      pmt::to_uint64(v);
  }

  v = pmt::dict_ref(m, pmt::mp(value(DECODER_RESAMPLING_RATIO)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    d_sigmf.global.access<satNOGS::GlobalT> ().decoder_resampling_ratio =
      pmt::to_float(v);
  }

  /**
   * According to the sigMF specification a capture segment must contain the
   * sample_start field. However, some fields that are described in the capture
   * segment of the sigMF (e.g sample_start and datetime) are also described in
   * the annotation segment. As long as we get the metadata keys from the
   * generic satnogs metadata pmt, we dont have a way to distinguish between
   * pmts that refer to captures or annotation. Thus, if we find the unique key
   * frequency (or CENTER_FREQ of satnogs metadata) we automatically assume
   * a capture segment and we also search for sample_start, datetime and
   * global_index in the received pmt.
   */
  v = pmt::dict_ref(m, pmt::mp(value(CENTER_FREQ)), pmt::PMT_NIL);
  // The key frequency of capture segment found inside received pmt.
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    new_capture.access<core::CaptureT> ().frequency =
      pmt::to_double(v);
    // Now search for datetime and sample_start
    v = pmt::dict_ref(m, pmt::mp(value(SAMPLE_START)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_capture.access<core::CaptureT> ().sample_start =
        pmt::to_uint64(v);
    }
    v = pmt::dict_ref(m, pmt::mp(value(TIME)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_capture.access<core::CaptureT> ().datetime =
        pmt::symbol_to_string(v);
    }
    d_sigmf.captures.emplace_back(new_capture);
  }

  /**
   * Following the same logic as with the capture segments, we distinguish the
   * annotation segments using the sample_count field. Thus, if we find the
   * sample_count key (or SAMPLE_CNT of satnogs metadata) inside the received
   * pmt, then we are sure that we need to append a new annotation segment. Then
   * we try to find every other annotation key inside the pmt.
   */
  v = pmt::dict_ref(m, pmt::mp(value(SAMPLE_CNT)), pmt::PMT_NIL);
  if (!pmt::equal(v, pmt::PMT_NIL)) {
    // The sample_count key of the annotation segment found inside pmt
    new_annotation.access<core::AnnotationT> ().sample_count =
      pmt::to_uint64(v);
    // Search for every other possible annotation key of different namespaces
    v = pmt::dict_ref(m, pmt::mp(value(PDU)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      uint8_t *b = (uint8_t *) pmt::blob_data(v);
      size_t len = pmt::blob_length(v);
      new_annotation.access<satNOGS::AnnotationT> ().decoder_data =
        base64_encode(b, len);
    }

    v = pmt::dict_ref(m, pmt::mp(value(TIME)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<satNOGS::AnnotationT> ().time =
        pmt::symbol_to_string(v);
    }

    v = pmt::dict_ref(m, pmt::mp(value(DECODER_CRC_VALID)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<satNOGS::AnnotationT> ().decoder_crc_valid =
        pmt::to_bool(v);
    }

    v = pmt::dict_ref(m, pmt::mp(value(SAMPLE_START)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<core::AnnotationT> ().sample_start =
        pmt::to_uint64(v);
    }

    v = pmt::dict_ref(m, pmt::mp(value(DECODER_SYMBOL_ERASURES)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<satNOGS::AnnotationT> ().decoder_symbol_erasures =
        pmt::to_uint64(v);
    }

    v = pmt::dict_ref(m, pmt::mp(value(DECODER_CORRECTED_BITS)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<satNOGS::AnnotationT> ().decoder_corrected_bits =
        pmt::to_uint64(v);
    }

    v = pmt::dict_ref(m, pmt::mp(value(FREQ_OFFSET)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<satNOGS::AnnotationT> ().frequency_offset =
        pmt::to_double(v);
    }

    v = pmt::dict_ref(m, pmt::mp(value(SNR)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<satNOGS::AnnotationT> ().snr = pmt::to_float(v);
    }

    v = pmt::dict_ref(m, pmt::mp(value(COMMENT)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<core::AnnotationT> ().comment =
        pmt::symbol_to_string(v);
    }

    v = pmt::dict_ref(m, pmt::mp(value(ANTENNA_AZIMUTH)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<antenna::AnnotationT> ().azimuth_angle =
        pmt::to_double(v);
    }

    v = pmt::dict_ref(m, pmt::mp(value(ANTENNA_ELEVATION)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<antenna::AnnotationT> ().elevation_angle =
        pmt::to_double(v);
    }

    v = pmt::dict_ref(m, pmt::mp(value(ANTENNA_POLARIZATION)), pmt::PMT_NIL);
    if (!pmt::equal(v, pmt::PMT_NIL)) {
      new_annotation.access<antenna::AnnotationT> ().polarization =
        pmt::symbol_to_string(v);
    }

    d_sigmf.annotations.emplace_back(new_annotation);
  }
}

void
sigmf_metadata_impl::export_metadata(const std::string &filename)
{
  generate_filenames(&filename);
  std::ofstream f(d_metafile_name);
  std::stringstream json_output;
  json_output << json(d_sigmf).dump(2) << std::flush;
  f << json_output.rdbuf();
  f.close();
  create_archive(d_tar_name, d_metafile_name, filename);
}

void
sigmf_metadata_impl::generate_filenames(const std::string *filename)
{
  size_t last_dot_idx;
  size_t last_slash_idx;
  std::string tmp;
  std::string pure_name;
  std::string prefix;

  tmp = *filename;
  last_dot_idx = tmp.find_last_of(".");

  if (std::string::npos != last_dot_idx) {
    tmp.erase(last_dot_idx, tmp.length());
  }

  last_slash_idx = tmp.find_last_of("/");
  if (std::string::npos != last_slash_idx) {
    prefix = tmp.substr(0, last_slash_idx + 1);
    tmp.erase(0, last_slash_idx + 1);
  }
  pure_name = tmp;
  d_metafile_name = prefix;
  d_metafile_name.append(pure_name);
  d_metafile_name.append(".sigmf-meta");

  d_metadata_name = prefix;
  d_metadata_name.append(pure_name);
  d_metadata_name.append(".sigmf-data");

  d_tar_name = prefix;
  d_tar_name.append(pure_name);
  d_tar_name.append(".sigmf");
}

void
sigmf_metadata_impl::create_archive(const std::string tar_filename,
                                    const std::string metafile,
                                    const std::string metadata)
{
  TAR *pTar;

  std::string metafile_t = metafile;
  std::string metadata_t = metadata;

  size_t last_slash_idx = metafile_t.find_last_of("//");
  if (std::string::npos != last_slash_idx) {
    metafile_t.erase(0, last_slash_idx + 1);
  }
  last_slash_idx = d_metadata_name.find_last_of("//");
  if (std::string::npos != last_slash_idx) {
    d_metadata_name.erase(0, last_slash_idx + 1);
  }

  tar_open(&pTar, tar_filename.c_str(), NULL, 01 | 0100, 0644, TAR_GNU);
  tar_append_file(pTar, metafile.c_str(), metafile_t.c_str());
  tar_append_file(pTar, metadata.c_str(), d_metadata_name.c_str());
  tar_append_eof(pTar);
  tar_close(pTar);
}


void
sigmf_metadata_impl::set_global_datatype(std::string datatype)
{
  d_sigmf.global.access<core::GlobalT> ().datatype = datatype;
}

void
sigmf_metadata_impl::set_global_sample_rate(double sample_rate)
{
  d_sigmf.global.access<core::GlobalT> ().sample_rate = sample_rate;
}

void
sigmf_metadata_impl::set_global_version(std::string version)
{
  d_sigmf.global.access<core::GlobalT> ().version = version;
}

void
sigmf_metadata_impl::set_global_sha512(std::string sha512)
{
  d_sigmf.global.access<core::GlobalT> ().sha512 = sha512;
}

void
sigmf_metadata_impl::set_global_offset(uint32_t offset)
{
  d_sigmf.global.access<core::GlobalT> ().offset = offset;
}

void
sigmf_metadata_impl::set_global_description(std::string description)
{
  d_sigmf.global.access<core::GlobalT> ().description = description;
}

void
sigmf_metadata_impl::set_global_author(std::string author)
{
  d_sigmf.global.access<core::GlobalT> ().author = author;
}

void
sigmf_metadata_impl::set_global_meta_doi(std::string meta_doi)
{
  d_sigmf.global.access<core::GlobalT> ().meta_doi = meta_doi;
}

void
sigmf_metadata_impl::set_global_data_doi(std::string data_doi)
{
  d_sigmf.global.access<core::GlobalT> ().data_doi = data_doi;
}

void
sigmf_metadata_impl::set_global_recorder(std::string recorder)
{
  d_sigmf.global.access<core::GlobalT> ().recorder = recorder;
}

void
sigmf_metadata_impl::set_global_license(std::string license)
{
  d_sigmf.global.access<core::GlobalT> ().license = license;
}

void
sigmf_metadata_impl::set_global_hw(std::string hw)
{
  d_sigmf.global.access<core::GlobalT> ().hw = hw;
}

std::string
sigmf_metadata_impl::get_global_datatype()
{
  return d_sigmf.global.access<core::GlobalT> ().datatype;
}

double
sigmf_metadata_impl::get_global_sample_rate()
{
  return d_sigmf.global.access<core::GlobalT> ().sample_rate;
}

std::string
sigmf_metadata_impl::get_global_version()
{
  return d_sigmf.global.access<core::GlobalT> ().version;
}

std::string
sigmf_metadata_impl::get_global_sha512()
{
  return d_sigmf.global.access<core::GlobalT> ().sha512;
}

uint32_t
sigmf_metadata_impl::get_global_offset()
{
  return d_sigmf.global.access<core::GlobalT> ().offset;
}

std::string
sigmf_metadata_impl::get_global_description()
{
  return d_sigmf.global.access<core::GlobalT> ().description;
}

std::string
sigmf_metadata_impl::get_global_author()
{
  return d_sigmf.global.access<core::GlobalT> ().author;
}

std::string
sigmf_metadata_impl::get_global_meta_doi()
{
  return d_sigmf.global.access<core::GlobalT> ().meta_doi;
}

std::string
sigmf_metadata_impl::get_global_data_doi()
{
  return d_sigmf.global.access<core::GlobalT> ().data_doi;
}

std::string
sigmf_metadata_impl::get_global_recorder()
{
  return d_sigmf.global.access<core::GlobalT> ().recorder;
}

std::string
sigmf_metadata_impl::get_global_license()
{
  return d_sigmf.global.access<core::GlobalT> ().license;
}

std::string
sigmf_metadata_impl::get_global_hw()
{
  return d_sigmf.global.access<core::GlobalT> ().hw;
}

void
sigmf_metadata_impl::append_capture_segment(uint64_t sample_start)
{
  auto new_capture = sigmf::Capture<core::DescrT> ();
  new_capture.access<core::CaptureT> ().sample_start = sample_start;
  d_sigmf.captures.emplace_back(new_capture);
}

void
sigmf_metadata_impl::append_capture_segment(uint64_t sample_start,
    uint64_t global_index,
    double frequency,
    std::string datetime)
{
  auto new_capture = sigmf::Capture<core::DescrT> ();
  new_capture.access<core::CaptureT> ().sample_start = sample_start;
  new_capture.access<core::CaptureT> ().global_index = global_index;
  new_capture.access<core::CaptureT> ().frequency = frequency;
  new_capture.access<core::CaptureT> ().datetime = datetime;
  d_sigmf.captures.emplace_back(new_capture);
}

void
sigmf_metadata_impl::append_capture_segment(std::string capture_json)
{
  auto new_capture = sigmf::Capture<core::DescrT> ();
  new_capture.from_json(nlohmann::json::parse(capture_json));
  d_sigmf.captures.emplace_back(new_capture);
}

void
sigmf_metadata_impl::set_capture_global_index(uint64_t sample_start,
    uint64_t global_index)
{
  for (auto &i : d_sigmf.captures) {
    if (i.access<core::CaptureT> ().sample_start == sample_start) {
      i.access<core::CaptureT> ().global_index = global_index;
    }
  }
}

void
sigmf_metadata_impl::set_capture_frequency(uint64_t sample_start,
    double frequency)
{
  for (auto &i : d_sigmf.captures) {
    if (i.access<core::CaptureT> ().sample_start == sample_start) {
      i.access<core::CaptureT> ().frequency = frequency;
    }
  }
}

void
sigmf_metadata_impl::set_capture_datetime(uint64_t sample_start,
    std::string datetime)
{
  for (auto &i : d_sigmf.captures) {
    if (i.access<core::CaptureT> ().sample_start == sample_start) {
      i.access<core::CaptureT> ().datetime = datetime;
    }
  }
}

uint64_t
sigmf_metadata_impl::get_capture_global_index(uint64_t sample_start)
{
  for (auto &i : d_sigmf.captures) {
    if (i.access<core::CaptureT> ().sample_start == sample_start) {
      return i.access<core::CaptureT> ().global_index;
    }
  }
  return 0;
}

double
sigmf_metadata_impl::get_capture_frequency(uint64_t sample_start)
{
  for (auto &i : d_sigmf.captures) {
    if (i.access<core::CaptureT> ().sample_start == sample_start) {
      return i.access<core::CaptureT> ().frequency;
    }
  }
  return 0;
}

std::string
sigmf_metadata_impl::get_capture_datetime(uint64_t sample_start)
{
  for (auto &i : d_sigmf.captures) {
    if (i.access<core::CaptureT> ().sample_start == sample_start) {
      return i.access<core::CaptureT> ().datetime;
    }
  }
  return 0;
}

void
sigmf_metadata_impl::append_annotation_segment(uint64_t sample_start,
    uint64_t sample_count)
{
  auto new_annotation = sigmf::Annotation<core::DescrT, antenna::DescrT,
       satNOGS::DescrT> ();
  new_annotation.access<core::AnnotationT> ().sample_start = sample_start;
  new_annotation.access<core::AnnotationT> ().sample_count = sample_count;
  d_sigmf.annotations.emplace_back(new_annotation);
}

void
sigmf_metadata_impl::append_annotation_segment(uint64_t sample_start,
    uint64_t sample_count,
    std::string generator,
    std::string comment,
    double freq_lower_edge,
    double freq_upper_edge)
{
  auto new_annotation = sigmf::Annotation<core::DescrT, antenna::DescrT,
       satNOGS::DescrT> ();
  new_annotation.access<core::AnnotationT> ().sample_start = sample_start;
  new_annotation.access<core::AnnotationT> ().sample_count = sample_count;
  new_annotation.access<core::AnnotationT> ().generator = generator;
  new_annotation.access<core::AnnotationT> ().comment = comment;
  new_annotation.access<core::AnnotationT> ().freq_lower_edge =
    freq_lower_edge;
  new_annotation.access<core::AnnotationT> ().freq_upper_edge =
    freq_upper_edge;
  d_sigmf.annotations.emplace_back(new_annotation);
}

void
sigmf_metadata_impl::append_annotation_segment(std::string annotation_json)
{
  auto new_anno = sigmf::Annotation<core::DescrT, antenna::DescrT,
       satNOGS::DescrT> ();
  new_anno.from_json(nlohmann::json::parse(annotation_json));
  d_sigmf.annotations.emplace_back(new_anno);
}

void
sigmf_metadata_impl::parse_json(std::string filename)
{
  std::ifstream f(filename);
  std::stringstream json_output;
  json_output << f.rdbuf();
  auto as_json = json::parse(json_output);
  d_sigmf = as_json;
}

sigmf::Global<core::DescrT, antenna::DescrT, satNOGS::DescrT> &
sigmf_metadata_impl::get_sigmf_global_segment()
{
  return d_sigmf.global;
}

sigmf::SigMFVector<sigmf::Capture<core::DescrT> > &
sigmf_metadata_impl::get_sigmf_captures_segment()
{
  return d_sigmf.captures;
}

sigmf::SigMFVector <
sigmf::Annotation<core::DescrT, antenna::DescrT, satNOGS::DescrT> > &
sigmf_metadata_impl::get_sigmf_annotations_segment()
{
  return d_sigmf.annotations;
}

sigmf::SigMF<sigmf::Global<core::DescrT, antenna::DescrT, satNOGS::DescrT>,
      sigmf::Capture<core::DescrT>,
      sigmf::Annotation<core::DescrT, antenna::DescrT, satNOGS::DescrT> > &
      sigmf_metadata_impl::get_sigmf()
{
  return d_sigmf;
}

void
sigmf_metadata_impl::initialize_global(std::string datatype, double sample_rate,
                                       std::string version, std::string sha512,
                                       uint32_t offset, std::string description,
                                       std::string author, std::string meta_doi,
                                       std::string data_doi,
                                       std::string recorder,
                                       std::string license, std::string hw,
                                       std::string antenna_model, std::string antenna_type,
                                       std::string antenna_version, float antenna_gain,
                                       bool antenna_steerable, uint64_t decoder_phase,
                                       double decoder_resampling_ratio)
{
  d_sigmf.global.access<core::GlobalT> ().datatype = datatype;
  d_sigmf.global.access<core::GlobalT> ().sample_rate = sample_rate;
  d_sigmf.global.access<core::GlobalT> ().version = version;
  d_sigmf.global.access<core::GlobalT> ().sha512 = sha512;
  d_sigmf.global.access<core::GlobalT> ().offset = offset;
  d_sigmf.global.access<core::GlobalT> ().description = description;
  d_sigmf.global.access<core::GlobalT> ().author = author;
  d_sigmf.global.access<core::GlobalT> ().meta_doi = meta_doi;
  d_sigmf.global.access<core::GlobalT> ().data_doi = data_doi;
  d_sigmf.global.access<core::GlobalT> ().recorder = recorder;
  d_sigmf.global.access<core::GlobalT> ().license = license;
  d_sigmf.global.access<core::GlobalT> ().hw = hw;
  d_sigmf.global.access<antenna::GlobalT> ().model = antenna_model;
  d_sigmf.global.access<antenna::GlobalT> ().type = antenna_type;
  d_sigmf.global.access<antenna::GlobalT> ().gain = antenna_gain;
  d_sigmf.global.access<antenna::GlobalT> ().version = antenna_version;
  d_sigmf.global.access<antenna::GlobalT> ().steerable = antenna_steerable;
  d_sigmf.global.access<satNOGS::GlobalT> ().decoder_phase = decoder_phase;
  d_sigmf.global.access<satNOGS::GlobalT> ().decoder_resampling_ratio =
    decoder_resampling_ratio;
}

} /* namespace satnogs */
} /* namespace gr */

