#pragma once

#include "IAlgorithm.hpp"
#include "Types.hpp"

#include <memory>

namespace bwe
{

/**
 * @brief Creates the algorithm.
 *
 * @ingroup BandwidthEstimator
*/
class AlgorithmFactory
{
public:
    /**
     * @brief Creating the algorithm based on the config
     */
	static std::unique_ptr<IAlgorithm> Create(const Config& config);
};

}
