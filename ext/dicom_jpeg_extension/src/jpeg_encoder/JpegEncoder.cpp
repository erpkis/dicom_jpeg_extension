#include "jpeg_encoder.h"
#include <dcmtk/dcmdata/dcdeftag.h>
#include <dcmtk/dcmdata/dcelem.h>
#include <dcmtk/dcmimgle/dcmimage.h>
#include <jpeglib.h>
#include <stdexcept>


std::vector<uint8_t> JpegEncoder::dicom_to_jpeg(DcmDataset* dataset, const std::string& dicom_path, int quality){
    if(dataset == nullptr){
      throw std::runtime_error("Brak datasetu do przekonwertowania.");
    }
    OFCondition status;
    // wyodrebnienie danych obrazowych z dicom tagow
    Uint16 rows, cols, samples_per_pixel;
    OFString photometric_str;
    
    dataset->findAndGetUint16(DCM_Rows, rows); // wysokosc w pixelach
    dataset->findAndGetUint16(DCM_Columns, cols); // szerokosc w pixelach
    dataset->findAndGetUint16(DCM_SamplesPerPixel, samples_per_pixel); // ilosc bajtow na pixel jak rgb to beda 3 a jak mono to 1
    dataset->findAndGetOFString(DCM_PhotometricInterpretation, photometric_str); // moze zwrocic RGB, MONOCHROME1, MONOCHROME2 itd.
    
    std::string photometric(photometric_str.c_str());
    
    std::vector<uint8_t> rgb_data; // 8 bitów na RGB
    
    // OT/DOC modalnosc z rgb
    if (photometric == "RGB" || samples_per_pixel == 3) {
        
        DcmElement* pixel_element = nullptr;
        status = dataset->findAndGetElement(DCM_PixelData, pixel_element); // wyodrebnienie tagu + wartosci do pixel_element
        
        if (status.bad() || pixel_element == nullptr) {
            throw std::runtime_error("No pixel data found");
        }
        
        Uint8* pixel_data = nullptr; // wartosc tagu DCM_PixelData bo wyzej mamy tag+wartosc nie sama wartosc
        status = pixel_element->getUint8Array(pixel_data); // wyodrebnienie samych pixeli moze zwrocic blad jak nie beda 8 bitowe
        
        if (status.bad() || pixel_data == nullptr) {
            throw std::runtime_error("Failed to access pixel data");
        }
        
        unsigned long data_size = rows * cols * 3;
        rgb_data.assign(pixel_data, pixel_data + data_size); // przekopiowanie wartosci wskaznika od poczatku pixeli do konca wskaznika (pixel + size)
        
    } else {
        // MONOCHROME
        
        DicomImage* image = new DicomImage(dicom_path.c_str());
        
        if (image == nullptr || image->getStatus() != EIS_Normal) {
            if (image) delete image;
            throw std::runtime_error("Failed to load grayscale DICOM image");
        }
        
        rows = image->getHeight();
        cols = image->getWidth();
        
        int ok = 0;
        if (image->getVoiLutCount() > 0) ok = image->setVoiLut(0);
        else if (image->getWindowCount() > 0) ok = image->setWindow(0);
        if (!ok) image->setMinMaxWindow();

        const void* pixel_data = image->getOutputData(8, 0, 0); // 8 bitow do jpeg, nie potrzebujemy wiecej bo nie musi to byc az tak precyzyjne nawet jesli obrazek bedzie mial w tagu "BITSALLOCATED" 16 bitow to zostanie znormalizowany do podanej przez mnie wartosci. Frame czyli która klatke mam wyjąć w naszym przypadku bedzie to zawsze 0 bo mamy modalnosc gdzie wystepuje 1 klatka per 1 dicom (MR/CT/DX). Planar = 0, bo monohrome procesujemy inna wartosc moglaby byc przy rgb. A zwracam void* poniewaz ta funkcja moze zwrocic rozne wartosci bitow w zaleznosci co bedzie pierwszym parametrem tej funkcji
        
        if (pixel_data == nullptr) {
            delete image;
            throw std::runtime_error("Failed to get pixel data");
        }
        
        const uint8_t* gray_data = static_cast<const uint8_t*>(pixel_data); // przekopiowanie danych
        rgb_data.resize(rows * cols * 3); // zwiekszenie rozmiaru przed konwersja na rgb
        
        for (unsigned long i = 0; i < rows * cols; i++) {
            rgb_data[i * 3 + 0] = gray_data[i];  // R
            rgb_data[i * 3 + 1] = gray_data[i];  // G
            rgb_data[i * 3 + 2] = gray_data[i];  // B
            // cala petla polega na przekonwertowaniu skali szarosci na rgb a konwersja skali szarosci na rgb polega na tym ze kazda wartosc np. [128] zapisujemy w rgb w sposob (128,128,128)
        }
        
        delete image;
    }
        
    std::vector<uint8_t> jpeg_data = encode_to_jpeg(rgb_data.data(), cols, rows, quality); // konwersja rgb na jpeg za pomoca funkcji wyzej
    
    return jpeg_data;
};

// przekodowanie RGB na JPEG
std::vector<uint8_t> JpegEncoder::encode_to_jpeg(const uint8_t* rgb_data, int width, int height, int quality1){
  if(rgb_data == nullptr){
      throw std::runtime_error("Brak datasetu do przekonwertowania.");
    }
    struct jpeg_compress_struct cinfo; // struktura odpowiadajająca za kompresję do jpeg
    struct jpeg_error_mgr jerr; // error handler - jak jakies bledy beda to to przechwyci
    
    cinfo.err = jpeg_std_error(&jerr); // inicjalizacja przechwytywania bledow kompresji do jpeg
    jpeg_create_compress(&cinfo); // inicjalizacja narzedzia do kompresji, przed tym wazne żeby zainicjalizować error handlera patrz linjike wyzej
    
    unsigned char* jpeg_buffer = nullptr; //wskaznik do danych skompresowanych w jpeg, PAMIETAC ZWOLNIC PAMIEC!
    unsigned long jpeg_size = 0; // wielkosc danego jpega w bajtach
    jpeg_mem_dest(&cinfo, &jpeg_buffer, &jpeg_size); // operacje zapisujemy w pamięci, nie na dysku. Wrzucamy referencje do jpeg_buffera i jpeg_size bo jpeg_mem_dest zmodyfikuje te wartosci!
    
    cinfo.image_width = width; // szerokosc jpeg
    cinfo.image_height = height; // wysokosc jpeg
    cinfo.input_components = 3; // RGB (3 bajty na piksel)
    cinfo.in_color_space = JCS_RGB; // przestrzen barw danych zrodlowych
    
    jpeg_set_defaults(&cinfo); // domyslne ustawienie profilu jpeg (tabele huffmana, kwantyzacji itd.)
    jpeg_set_quality(&cinfo, quality1, TRUE); // ustawienie poziomu kompresji, force_baseline gwarantuje kompatybilnosc z dekoderami JPEG, jakbym dal false to moze byc lepsze jakosciowo ale nie wszystkie dekodery to otworza. Gwarantuje mi to 8 bitowe tablice kwantyzacji
    jpeg_start_compress(&cinfo, TRUE); // start kompresji, write_all_tables na true bo automatycznie biblioteka zapisze mi naglowki oraz parametry obrazu
    
    JSAMPROW row_pointer[1]; /* wzkaznik do jednego wiersza pikseli, bo libjpeg oczekuje tutaj tablicy wskaznikow. A rozmiar = 1 bo jedna linia na pętle */
    int row_stride = width * 3; // ilosc bajtow na wiersz, *3 bo rgb 3 bajty na piksel
    
    while (cinfo.next_scanline < cinfo.image_height) { // skanowanie linia po linii, inkrementacja po wywolaniu jpeg_write_scanlines (wywolywanie wiersz po wierszu obrazka az nie trafi do maksymalnej dlugosci obrazka)
        row_pointer[0] = const_cast<JSAMPLE*>(&rgb_data[cinfo.next_scanline * row_stride]); // przejscie do odpowiedniego bajtu w tablicy i pobranie adresu pierwszego bajtu w tym wierszu czyli ustawienie sie na poczatku (cala wysokosc obrazka jest podzielona na wiersze). Po czym usuniecie consta (bezpieczne bo tylko czyta nie zapisuje) i przekonwertowanie (const uint8_t* -> unsigned char* czyli JSAMPLE*) JSAMPROW bo JSAMPLE* == JSAMPROW wg jpeglib.h
        jpeg_write_scanlines(&cinfo, row_pointer, 1); // zapisanie jednej linii odczytanej do kompresora, num_lines = 1 wskazuje ile wierszy mam zapisac
    }
    
    jpeg_finish_compress(&cinfo); // zakonczenie kompresji
    
    std::vector<uint8_t> result(jpeg_buffer, jpeg_buffer + jpeg_size); // jpeg_buffer + jpeg_size = koniec wskaznika czyli przekopiuj od poczatku do konca + tworzenie kopii czyli nie bedzie wskaznikiem 
    
    jpeg_destroy_compress(&cinfo); // wyczyszczenie obiektu kompresji
    free(jpeg_buffer); // zwolnienie pamieci z jpeg_buffera
    
    return result;
}