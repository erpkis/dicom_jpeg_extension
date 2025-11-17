#include <cstring>
#include <stdexcept>
#include <vector>
#include <rice/rice.hpp>
#include <rice/stl.hpp>
#include <ruby.h>
#include <ruby/thread.h>
#include <exception>
#include "../src/dicom_image_conventer.h"

using namespace Rice;

struct DicomJPEGConventer {
    DicomImageConverter* dicom_image_conventer;
    ConversionResult result;
    std::exception_ptr exception;

    DicomJPEGConventer(DicomImageConverter* image_conventer) : dicom_image_conventer(image_conventer), exception(nullptr){};
};

void* extract_image_without_gvl(void* data){
  DicomJPEGConventer* query = static_cast<DicomJPEGConventer*>(data);
  try {
    query->result = query->dicom_image_conventer->extract_dicom();
  }catch(...){
    query->exception = std::current_exception();
  }

  return nullptr;
};

Hash binding_extract_image(DicomImageConverter& dicom_image_conventer){
    DicomJPEGConventer query(&dicom_image_conventer);
    rb_thread_call_without_gvl(
        extract_image_without_gvl,
        &query,
        NULL,
        NULL
    );
    if(query.exception){
        try {
        std::rethrow_exception(query.exception);
        }catch(const std::exception& e){
        throw std::runtime_error(e.what());
        }
    }

  if(query.result.data.empty()){
    throw std::runtime_error("Blad w pobieraniu pixeli.");
  }
    // zwracam jako ruby string
    // rb_str_new oczekuje chara
    VALUE rb_jpeg = rb_str_new(
        reinterpret_cast<const char*>(query.result.data.data()), query.result.data.size()
    );

    Hash resultHash;

    resultHash["data"] = Object(rb_jpeg);
    resultHash["contentType"] = query.result.content_type;
    return resultHash;
}



