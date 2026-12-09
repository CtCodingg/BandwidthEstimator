add_library(BandwidthEstimator STATIC
  	src/AlgorithmFactory.hpp
	src/Estimator.hpp
	src/IAlgorithm.hpp
	src/Player.hpp
	src/Recorder.hpp
	src/Types.hpp
	src/AimdAlgorithm.hpp
	src/RttTrendAlgorithm.hpp
	src/TfrcAlgorithm.hpp
	src/AimdAlgorithm.cpp
	src/AlgorithmFactory.cpp
	src/Estimator.cpp
	src/Player.cpp
	src/Recorder.cpp
	src/RttTrendAlgorithm.cpp
	src/TfrcAlgorithm.cpp  
)

target_include_directories(BandwidthEstimator
	PUBLIC ..
)

organize_target_folder(BandwidthEstimator)

if(enable_unittests)
	add_subdirectory(unit_test)
endif()