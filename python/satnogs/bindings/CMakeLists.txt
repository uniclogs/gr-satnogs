# Copyright 2020 Free Software Foundation, Inc.
#
# This file is part of GNU Radio
#
# SPDX-License-Identifier: GPL-3.0-or-later
#

# ##############################################################################
# Check if there is C++ code at all
# ##############################################################################
if(NOT satnogs_sources)
  message(STATUS "No C++ sources... skipping python bindings")
  return()
endif(NOT satnogs_sources)

# ##############################################################################
# Check for pygccxml
# ##############################################################################
gr_python_check_module_raw("pygccxml" "import pygccxml" PYGCCXML_FOUND)

include(GrPybind)

# ##############################################################################
# Python Bindings
# ##############################################################################

set(satnogs_python_files
    # cmake-format: sortable
    ber_calculator_python.cc
    crc_async_python.cc
    crcpp_python.cc
    doppler_correction_cc_python.cc
    doppler_correction_python.cc
    dummy_doppler_correction_python.cc
    ogg_encoder_python.cc
    ogg_source_python.cc
    python_bindings.cc
    rigctl_doppler_correction_python.cc
    waterfall_sink_python.cc
    whitening_python.cc)

gr_pybind_make_oot(satnogs ../../.. gr::satnogs "${satnogs_python_files}")

# copy in bindings .so file for use in QA test module
add_custom_target(
  copy_bindings_for_tests ALL
  COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_BINARY_DIR}/*.so"
          ${CMAKE_BINARY_DIR}/test_modules/gnuradio/satnogs/
  DEPENDS satnogs_python)

install(
  TARGETS satnogs_python
  DESTINATION ${GR_PYTHON_DIR}/gnuradio/satnogs
  COMPONENT pythonapi)
