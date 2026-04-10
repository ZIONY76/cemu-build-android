#include "input/api/ControllerState.h"

bool ControllerState::operator==(const ControllerState& other) const
{
	// Compare button state
	if (!(buttons == other.buttons))
		return false;

	// Compare analog axes - use threshold to avoid jitter from near-zero noise
	// NOTE: Previously this block was commented out, causing camera/stick input to be silently
	// dropped because state changes were never detected. All axis comparisons must be active.
	if (std::abs(axis.x - other.axis.x) > kAxisThreshold)
		return false;
	if (std::abs(axis.y - other.axis.y) > kAxisThreshold)
		return false;
	if (std::abs(rotation.x - other.rotation.x) > kAxisThreshold)
		return false;
	if (std::abs(rotation.y - other.rotation.y) > kAxisThreshold)
		return false;
	if (std::abs(trigger.x - other.trigger.x) > kAxisThreshold)
		return false;
	if (std::abs(trigger.y - other.trigger.y) > kAxisThreshold)
		return false;

	return true;
}
