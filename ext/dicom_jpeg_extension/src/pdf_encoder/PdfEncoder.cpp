#include "pdf_encoder.h"
#include <dcmtk/dcmdata/dcdeftag.h>
#include <dcmtk/dcmdata/dcelem.h>
#include <stdexcept>


std::vector<uint8_t> PdfEncoder::extract_dicom_to_pdf(DcmDataset *dataset){
    if(dataset == nullptr){
        throw std::runtime_error("Brak datasetu aby wyodrebnic dokument.");
    }

    DcmElement* doc_element = nullptr;
    OFCondition status = dataset->findAndGetElement(DCM_EncapsulatedDocument, doc_element);

    if(status.bad() || doc_element == nullptr){
        // brak encapsulated data
        throw std::runtime_error("Brak danych DOC w dicom.");
    }

    Uint8* pdf_data = nullptr;
    unsigned long pdf_size = doc_element->getLength();
    status = doc_element->getUint8Array(pdf_data);

    if(status.bad() || pdf_data == nullptr || pdf_size == 0){
        // brak danych
        throw std::runtime_error("Nie mozna wyodrebnic danych z dokumentu.");
    }

    return std::vector<uint8_t>(pdf_data, pdf_data + pdf_size);
}