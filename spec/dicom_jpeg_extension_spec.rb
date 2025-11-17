require 'spec_helper'
require 'dicom_jpeg_extension'
require 'fileutils'
require 'tmpdir'
require 'pry'
RSpec.describe DicomJpegExtension do
let(:test_data_dir) { File.join(Dir.pwd, 'ext/dicom_jpeg_extension/test/test_data') }
  let(:output_dir) { Dir.mktmpdir('dicom_converter_test') }
  
  after(:each) do
    FileUtils.rm_rf(output_dir) if File.exist?(output_dir)
  end

  describe 'version' do
    it 'has a version number' do
      expect(DicomJpegExtension::VERSION).not_to be nil
      expect(DicomJpegExtension::VERSION).to match(/\d+\.\d+\.\d+/)
    end
  end

  describe '.convert_to_jpeg' do
    context 'with valid DICOM OT file' do
      let(:input_dicom) { File.join(test_data_dir, 'valid_rgb.dcm') }
      let(:output_jpeg) { File.join(output_dir, 'output.jpg') }

      it 'converts DICOM to JPEG successfully' do
        skip "Test DICOM file not available" unless File.exist?(input_dicom)
        
        result = DicomJpegExtension.convert_to_file(input_dicom, output_jpeg)
        
        expect(File.exist?(result)).to be true
        expect(File.size(result)).to be > 0
      end

      it 'creates valid JPEG file with correct magic bytes' do
        skip "Test DICOM file not available" unless File.exist?(input_dicom)
        
        result = DicomJpegExtension.convert_to_file(input_dicom, output_jpeg)
        
        File.open(result, 'rb') do |f|
          magic_bytes = f.read(2).bytes
          expect(magic_bytes).to eq([0xFF, 0xD8]) # JPEG magic bytes
        end
      end

      it 'creates JPEG with reasonable file size' do
        skip "Test DICOM file not available" unless File.exist?(input_dicom)
        
        result = DicomJpegExtension.convert_to_file(input_dicom, output_jpeg)
        
        file_size = File.size(result)
        expect(file_size).to be > 1000 # At least 1KB
        expect(file_size).to be < 10_000_000 # Less than 10MB
      end
    end

    context 'with invalid input' do
      let(:output_jpeg) { File.join(output_dir, 'output.jpg') }

      it 'raises error for non-existent input file' do
        non_existent = File.join(test_data_dir, 'non_existent.dcm')
        
        expect {
          DicomJpegExtension.convert_to_file(non_existent, output_jpeg)
        }.to raise_error(RuntimeError, /Failed to load DICOM/)
      end

      it 'raises error for non-DICOM file' do
        text_file = File.join(output_dir, 'text.txt')
        File.write(text_file, 'This is not a DICOM file')
        
        expect {
          DicomJpegExtension.convert_to_file(text_file, output_jpeg)
        }.to raise_error(RuntimeError)
      end

      it 'raises error for empty input path' do
        expect {
          DicomJpegExtension.convert_to_file('', output_jpeg)
        }.to raise_error(RuntimeError)
      end

      it 'raises error for empty output path' do
        input_dicom = File.join(test_data_dir, 'valid_rgb.dcm')
        skip "Test DICOM file not available" unless File.exist?(input_dicom)
        
        expect {
          DicomJpegExtension.convert_to_file(input_dicom, '')
        }.to raise_error(StandardError)
      end
    end

    context 'with different DICOM modalities' do
      it 'converts DOC modality DICOM' do
        input_dicom = File.join(test_data_dir, 'doc.dcm')
        output_jpeg = File.join(output_dir, 'doc_output')
        
        skip "DOC test file not available" unless File.exist?(input_dicom)
        
        result = DicomJpegExtension.convert_to_file(input_dicom, output_jpeg)
        expect(File.exist?(result)).to be true
      end

      it 'converts OT modality DICOM' do
        input_dicom = File.join(test_data_dir, 'ot_pdf.dcm')
        output_jpeg = File.join(output_dir, 'ot_output')
        
        skip "OT test file not available" unless File.exist?(input_dicom)
        
        result = DicomJpegExtension.convert_to_file(input_dicom, output_jpeg)
        expect(File.exist?(result)).to be true
      end
    end

    context 'with output directory handling' do
      let(:input_dicom) { File.join(test_data_dir, 'ot_pdf.dcm') }

      it 'creates output in nested directories' do
        skip "Test DICOM file not available" unless File.exist?(input_dicom)
        
        nested_output = File.join(output_dir, 'level1', 'level2', 'output')
        FileUtils.mkdir_p(File.dirname(nested_output))
        
        result = DicomJpegExtension.convert_to_file(input_dicom, nested_output)
        expect(File.exist?(result)).to be true
      end

      it 'overwrites existing output file' do
        skip "Test DICOM file not available" unless File.exist?(input_dicom)
        
        output_jpeg = File.join(output_dir, 'output')
        
        # First conversion
        res = DicomJpegExtension.convert_to_file(input_dicom, output_jpeg)
        first_mtime = File.mtime(res)
        
        sleep 0.1
        
        # Second conversion (overwrite)
        res = DicomJpegExtension.convert_to_file(input_dicom, output_jpeg)
        second_mtime = File.mtime(res)
        
        expect(second_mtime).to be > first_mtime
      end
    end
  end

  describe 'thread safety' do
    let(:input_dicom) { File.join(test_data_dir, 'ot_pdf.dcm') }

    it 'handles concurrent conversions safely' do
      skip "Test DICOM file not available" unless File.exist?(input_dicom)
      
      threads = []
      errors = []
      
      10.times do |i|
        threads << Thread.new do
          begin
            output = File.join(output_dir, "thread_#{i}")
            res = DicomJpegExtension.convert_to_file(input_dicom, output)
            
            unless File.exist?(res) && File.size(res) > 0
              errors << "Thread #{i} failed to create valid output"
            end
          rescue => e
            errors << "Thread #{i} raised error: #{e.message}"
          end
        end
      end
      
      threads.each(&:join)
      
      expect(errors).to be_empty, "Thread safety issues: #{errors.join(', ')}"
    end

    it 'handles rapid sequential conversions' do
      skip "Test DICOM file not available" unless File.exist?(input_dicom)
      
      errors = []
      
      20.times do |i|
        begin
          output = File.join(output_dir, "sequential_#{i}")
          res = DicomJpegExtension.convert_to_file(input_dicom, output)
          
          unless File.exist?(res) && File.size(res) > 0
            errors << "Iteration #{i} failed"
          end
        rescue => e
          errors << "Iteration #{i} error: #{e.message}"
        end
      end
      
      expect(errors).to be_empty
    end
  end

 
  describe 'error messages' do
    it 'provides meaningful error for corrupted DICOM' do
      corrupted_file = File.join(output_dir, 'corrupted.dcm')
      File.write(corrupted_file, Random.bytes(1000))
      
      output_jpeg = File.join(output_dir, 'output')
      
      expect {
        DicomJpegExtension.convert_to_file(corrupted_file, output_jpeg)
      }.to raise_error(RuntimeError) do |error|
        expect(error.message).not_to be_empty
        expect(error.message.downcase).to match(/dicom/)
      end
    end
  end

  describe 'integration scenarios' do
    context 'PACS workflow simulation' do
      let(:input_dicom) { File.join(test_data_dir, 'ot_pdf.dcm') }

      it 'converts multiple documents in batch' do
        documents = (1..5).map do |i|
          {
            input: input_dicom,
            output: File.join(output_dir, "batch_#{i}")
          }
        end
        
        results = documents.map do |doc|
          begin
            result = DicomJpegExtension.convert_to_file(doc[:input], doc[:output])
            File.exist?(result)
          rescue
            false
          end
        end
        
        expect(results.all?).to be true
      end
    end
  end
end