#ifndef SR_ENCODER_H
#define SR_ENCODER_H

#include <dcmtk/dcmdata/dcdatset.h>
#include <vector>

class SrEncoder {
    public:
        static std::vector<uint8_t> dicom_to_sr(DcmDataset* dataset);
};

#endif