require_relative 'dicom_jpeg_extension/version'
require 'dicom_jpeg_extension.so'

# Main module (namespace for all your code)
module DicomJpegExtension
  class Error < StandardError; end
  
  def self.convert(dicom_path, quality= 90)
    converter = DicomImageConverter.new(dicom_path, quality)
    converter.get_jpeg_from_dicom
  end
  
  def self.convert_to_file(dicom_path, output_path, quality= 90)
    raise "Output path not provided" if output_path.nil? || output_path.empty?

    data = convert(dicom_path, quality)
    
    case data["contentType"]
    when 'image/jpeg'
      output_path = "#{output_path}.jpeg"
    when 'text/html'
      output_path = "#{output_path}.html"
    when 'application/pdf'
      output_path = "#{output_path}.pdf"
    end
    
    File.open(output_path, 'wb') do |f|
      f.write(data["data"])
    end
    
    output_path
  end
end