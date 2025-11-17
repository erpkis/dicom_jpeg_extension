#include <ruby.h>
#include <ruby/thread.h>
#include "ruby/internal/globals.h"

#include "bindings/dicom_jpeg_conventer.cpp"
#include "src/dicom_image_conventer.h"

extern "C"
void Init_dicom_jpeg_extension() {
    Data_Type<DicomImageConverter> rb_cDicomImageConverter = define_class<DicomImageConverter>("DicomImageConverter")
    .define_constructor(Constructor<DicomImageConverter, std::string, int>())
    .define_method("get_jpeg_from_dicom", &binding_extract_image);
}