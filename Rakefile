require 'bundler/gem_tasks'
require 'rspec/core/rake_task'

# =============================================================================
# DEFAULT TASK
# =============================================================================

task default: :spec

# =============================================================================
# COMPILATION TASKS
# =============================================================================

desc 'Compile C++ extension'
task :compile do
  ext_dir = 'ext/dicom_jpeg_extension'
  
  unless Dir.exist?(ext_dir)
    puts "Error: Extension directory not found: #{ext_dir}"
    exit 1
  end
  
  Dir.chdir(ext_dir) do
    puts "Compiling extension in #{ext_dir}..."
    
    sh 'bash install.sh'
  end
  
  # Copy .so file to lib directory
  so_file = Dir["#{ext_dir}/*.so"].first
  
  if so_file
    require 'fileutils'
    lib_dir = 'lib'
    FileUtils.mkdir_p(lib_dir)
    FileUtils.cp(so_file, lib_dir)
    puts "✓ Extension compiled: #{File.basename(so_file)}"
  else
    puts "✗ No .so file found after compilation"
    exit 1
  end
end

desc 'Clean compiled files'
task :clean do
  ext_dir = 'ext/dicom_converter'
  
  if Dir.exist?(ext_dir)
    Dir.chdir(ext_dir) do
      sh 'make clean' rescue nil
      FileUtils.rm_f('Makefile')
      FileUtils.rm_f(Dir['*.o'])
      FileUtils.rm_f(Dir['*.so'])
    end
  end
  
  FileUtils.rm_f('lib/dicom_converter/dicom_converter.so')
  puts "✓ Cleaned"
end

# =============================================================================
# RSPEC
# =============================================================================

desc 'Run RSpec tests'
RSpec::Core::RakeTask.new(:spec) do |t|
  t.rspec_opts = '--format documentation --color'
end

# Make sure extension is compiled before running tests
task :spec => :ensure_compiled

desc 'Ensure extension is compiled'
task :ensure_compiled do
  so_file = 'lib/dicom_jpeg_extension/dicom_jpeg_extension.so'
  cpp_file = 'ext/dicom_jpeg_extension/dicom_jpeg_extension.cpp'
  
  need_compile = false
  
  # Check if .so exists
  unless File.exist?(so_file)
    puts "Extension not found, compiling..."
    need_compile = true
  end
  
  # Check if source is newer than .so
  if !need_compile && File.exist?(cpp_file) && File.exist?(so_file)
    if File.mtime(cpp_file) > File.mtime(so_file)
      puts "Source code changed, recompiling..."
      need_compile = true
    end
  end
  
  Rake::Task[:compile].invoke if need_compile
end

desc 'Run tests with verbose output'
RSpec::Core::RakeTask.new(:spec_verbose) do |t|
  t.rspec_opts = '--format documentation --color --backtrace'
end

desc 'Run fast tests (skip performance tests)'
RSpec::Core::RakeTask.new(:spec_fast) do |t|
  t.rspec_opts = '--format documentation --color --tag ~performance'
end

# =============================================================================
# C++ TESTS
# =============================================================================

desc 'Compile and run C++ unit tests'
task :test_cpp do
  ext_dir = 'ext/dicom_jpeg_extension/test/build'
  
  Dir.chdir(ext_dir) do
    sh 'cmake ..' do |ok, res|
      unless ok
        puts "Failed to generate Makefile"
        exit 1
      end
    end
    
    sh 'make' do |ok, res|
      unless ok
        puts "Compilation failed"
        exit 1
      end
    end

    sh './converter_tests'
  end
end

# =============================================================================
# COMBINED TASKS
# =============================================================================

desc 'Clean, compile, and test'
task :build_and_test do
  Rake::Task[:clean].invoke
  Rake::Task[:compile].invoke
  Rake::Task[:spec].invoke
end

desc 'Run all tests (C++ and Ruby)'
task :test_all do
  puts "=" * 60
  puts "Running C++ Unit Tests"
  puts "=" * 60
  Rake::Task[:test_cpp].invoke
  
  puts "\n"
  puts "=" * 60
  puts "Running Ruby Integration Tests"
  puts "=" * 60
  Rake::Task[:spec].invoke
end