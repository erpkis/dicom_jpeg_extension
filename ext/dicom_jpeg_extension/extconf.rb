gem 'rice', '4.5.0'
require 'mkmf-rice'
have_library('dcmdata')
have_library('dcmjpeg')
have_library('dcmjpls')
have_library('dcmimgle')
have_library('dcmsr')
have_library('ofstd')
have_library('ijg8')
have_library('ijg12')
have_library('ijg16')
have_library('jpeg')

extension_name = 'dicom_jpeg_extension'
dir_config(extension_name)
pkg_config(extension_name)
$srcs = [
  'dicom_jpeg_extension.cpp',
  'src/DicomImageConventer.cpp',
  'src/jpeg_encoder/JpegEncoder.cpp',
  'src/sr_encoder/SrEncoder.cpp',
  'src/pdf_encoder/PdfEncoder.cpp',
]
$objs = [
  './src/DicomImageConventer.o',
  './src/jpeg_encoder/JpegEncoder.o',
  './src/sr_encoder/SrEncoder.o',
  './src/pdf_encoder/PdfEncoder.o',
  'dicom_jpeg_extension.o'
]
create_makefile(extension_name)