# Encoding: utf-8

# wersja gemu
require_relative 'lib/dicom_jpeg_extension/version'

Gem::Specification.new do |spec|
  spec.name          = "dicom_jpeg_extension" # nazwa
  spec.version       = DicomJpegExtension::VERSION
  spec.authors       = ["erpkis"]
  spec.email         = [""]
  spec.summary       = "Fast DICOM to JPEG converter using DCMTK and libjpeg"
  spec.homepage      = ""
  spec.license       = "MIT"
  spec.required_ruby_version = ">= 3.1.0"
  
  # ========================================
  # FILES (what to include in the gem)
  # ========================================
  
  spec.files = Dir[
    "lib/**/*",
    "ext/**/*",
    "README.md",
    "LICENSE",
    "*.gemspec"
  ]
  
  # The main Ruby file to load when someone does: require 'dicom_jpeg_extension'
  spec.require_paths = ["lib"]
  
  # ========================================
  # C++ EXTENSION (critical for your gem!)
  # ========================================
  
  spec.extensions    = ["ext/dicom_jpeg_extension/extconf.rb"] # sciezka do extconf
  
  # ========================================
  # RUNTIME DEPENDENCIES (required to use the gem)
  # ========================================
  
  # These gems MUST be installed for your gem to work
  # User's system will auto-install these when they install your gem
  
  # Rice: Bridges C++ and Ruby (converts C++ classes to Ruby classes)
  spec.add_runtime_dependency "rice", "~> 4.0"
  
  # ========================================
  # DEVELOPMENT DEPENDENCIES (only for gem developers)
  # ========================================
  
  # These are only needed when developing/testing the gem
  # Regular users don't need these
  
  # Rake: Build automation (compiling, testing, packaging)
  spec.add_development_dependency "rake", "~> 13.0"
  
  # # Rake-compiler: Helps compile C++ extensions
  spec.add_development_dependency "rake-compiler", "~> 1.2"
  
  # # Minitest: Testing framework
  # spec.add_development_dependency "minitest", "~> 5.0"
  
  # ========================================
  # SYSTEM DEPENDENCIES (documented, not enforced)
  # ========================================
  
  # These must be installed on the system BEFORE building the gem
  # RubyGems can't install these automatically - user must install via apt/brew/etc.
  
  spec.post_install_message = <<-MSG
    
    ========================================
    DICOM JPEG EXTENSION ZAINSTALOWANE!
    ========================================
  MSG
end