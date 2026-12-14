#include "dicom_image_conventer.h"
#include <dcmtk/dcmdata/dcdeftag.h>
#include <dcmtk/dcmdata/dctk.h>
#include <dcmtk/dcmdata/dcfilefo.h>
#include <dcmtk/dcmimgle/dcmimage.h>
#include <dcmtk/dcmjpeg/djdecode.h>
#include <dcmtk/dcmjpls/djdecode.h>, have_library('dcmjpls')
#include <dcmtk/dcmdata/dcrledrg.h>
#include <dcmtk/dcmsr/dsrdoc.h>
#include <dcmtk/dcmsr/dsrtypes.h>
#include <dcmtk/ofstd/ofcond.h>
#include <stdexcept>
#include "jpeg_encoder/jpeg_encoder.h"
#include "pdf_encoder/pdf_encoder.h"
#include "sr_encoder/sr_encoder.h"

bool DicomImageConverter::codex_registered = false;
std::mutex DicomImageConverter::codex_mutex;
std::mutex DicomImageConverter::dcmtk_mutex;

DicomImageConverter::DicomImageConverter(const std::string& dicom_path, int quality) : dicom_path(dicom_path), quality(quality){
  if (quality < 1 || quality > 100) {
        throw std::invalid_argument("Jakosc musi byc pomiedzy 1 a 100");
    }
    
    ensure_codecs_registered();
};

DicomImageConverter::~DicomImageConverter(){};

void DicomImageConverter::ensure_codecs_registered(){
  std::lock_guard<std::mutex> lock(codex_mutex);
    if (!codex_registered) {
        DJDecoderRegistration::registerCodecs();
        DJLSDecoderRegistration::registerCodecs();
        DcmRLEDecoderRegistration::registerCodecs();
        //  nie ma jpeg 2000 moze sie przydac w przyszlosci
        codex_registered = true;
    }
}

DicomContentType DicomImageConverter::detect_content(DcmDataset* dataset){
    OFString of_modality;
    OFString of_sop_class_uid;

    dataset->findAndGetOFString(DCM_Modality, of_modality);
    dataset->findAndGetOFString(DCM_SOPClassUID, of_sop_class_uid);

    std::string modality(of_modality.c_str());
    std::string sop_class(of_sop_class_uid.c_str());

    if(sop_class == "1.2.840.10008.5.1.4.1.1.104.1"){
        // sop classa pdf
        return DicomContentType::PDF;
    }

    if(modality == "SR" || sop_class.find("1.2.840.10008.5.1.4.1.1.88") != std::string::npos){
        // sop classa structure reporta
        return DicomContentType::SR;
    }

    DcmElement* pixel_element = nullptr;
    OFCondition status;
    status = dataset->findAndGetElement(DCM_PixelData, pixel_element); // wyodrebnienie tagu + wartosci do pixel_element
    
    if (status.good() && pixel_element != nullptr) {
    // pixele czyli da rade na jpeg
        return DicomContentType::IMAGE;
    }

    DcmElement* doc_element = nullptr;
    status = dataset->findAndGetElement(DCM_EncapsulatedDocument, doc_element);

    if(status.good() && doc_element != nullptr){
        return DicomContentType::DOC;
    }

    return DicomContentType::INVALID;

}

// extract_dicom posiada mutexa ktory chroni przed race condition inne metody sa wywolywane tylko przez to
ConversionResult DicomImageConverter::extract_dicom(){
    ConversionResult result;
    std::lock_guard<std::mutex> lock(dcmtk_mutex);

    DcmFileFormat fileformat;
    OFCondition status = fileformat.loadFile(dicom_path.c_str());
    // wczytanie pliku dicom i sprawdzenie czy sie wczytal
    if (status.bad()) {
        throw std::runtime_error("Failed to load DICOM file");
    }
    
    DcmDataset* dataset = fileformat.getDataset();

    DicomContentType content = detect_content(dataset);

    switch(content) {
        case DicomContentType::DOC:
        case DicomContentType::PDF:
            result.content_type = "application/pdf";
            result.data = PdfEncoder::extract_dicom_to_pdf(dataset);
            break;
        case DicomContentType::SR:
            result.data = SrEncoder::dicom_to_sr(dataset);
            result.content_type = "text/html";
            break;
        case DicomContentType::IMAGE:
            result.data = JpegEncoder::dicom_to_jpeg(dataset, dicom_path, quality);
            result.content_type = "image/jpeg";
            break;
        case DicomContentType::INVALID:
            default:
            throw std::runtime_error("Nieznany typ aby przetworzyc dicom.");
    }
    
    return result;
}