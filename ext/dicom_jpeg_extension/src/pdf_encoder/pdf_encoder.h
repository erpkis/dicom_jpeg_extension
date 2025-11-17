#ifndef PDF_ENCODER_H
#define PDF_ENCODER_H

#include <dcmtk/dcmdata/dcdatset.h>

class PdfEncoder {
    public:
    // klasa utility nie potrzeba konstruktorow
    PdfEncoder() = delete;
    PdfEncoder(const PdfEncoder&) = delete;
    PdfEncoder& operator=(const PdfEncoder&) = delete;

    static std::vector<uint8_t> extract_dicom_to_pdf(DcmDataset* dataset);
};
#endif