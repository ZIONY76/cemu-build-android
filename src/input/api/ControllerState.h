#pragma once

#include <glm/vec2.hpp>
#include <unordered_set>
#include "util/helpers/fspinlock.h"

enum class PositionVisibility {
	NONE = 0,
	FULL = 1,
	PARTIAL = 2
};

// helper class for storing and managing button press states in a thread-safe manner
struct ControllerButtonState
{
	ControllerButtonState() = default;
	ControllerButtonState(const ControllerButtonState& other)
	{
		this->m_pressedButtons = other.m_pressedButtons;
	}

	ControllerButtonState(ControllerButtonState&& other)
	{
		this->m_pressedButtons = std::move(other.m_pressedButtons);
	}

	void SetButtonState(uint32 buttonId, bool isPressed)
	{
		std::lock_guard _l(this->m_spinlock);
		if (isPressed)
			m_pressedButtons.insert(buttonId);
		else
			m_pressedButtons.erase(buttonId);
	}

	// set multiple buttons at once within a single lock interval
	void SetPressedButtons(std::span<uint32> buttonList)
	{
		std::lock_guard _l(this->m_spinlock);
		for (auto& buttonId : buttonList)
			m_pressedButtons.insert(buttonId);
	}

	// returns true if pressed
	bool GetButtonState(uint32 buttonId) const
	{
		std::lock_guard _l(this->m_spinlock);
		return m_pressedButtons.count(buttonId) != 0;
	}

	// remove pressed state for all pressed buttons in buttonsToUnset
	void UnsetButtons(const ControllerButtonState& buttonsToUnset)
	{
		std::scoped_lock _l(this->m_spinlock, buttonsToUnset.m_spinlock);
		for (auto id : buttonsToUnset.m_pressedButtons)
			m_pressedButtons.erase(id);
	}

	// returns true if no buttons are pressed
	bool IsIdle() const
	{
		std::lock_guard _l(this->m_spinlock);
		return m_pressedButtons.empty();
	}

	std::vector<uint32> GetButtonList() const
	{
		std::lock_guard _l(this->m_spinlock);
		return std::vector<uint32>(m_pressedButtons.begin(), m_pressedButtons.end());
	}

	bool operator==(const ControllerButtonState& other) const
	{
		std::scoped_lock _l(this->m_spinlock, other.m_spinlock);
		return m_pressedButtons == other.m_pressedButtons;
	}

	ControllerButtonState& operator=(ControllerButtonState&& other)
	{
		cemu_assert_debug(!other.m_spinlock.is_locked());
		std::scoped_lock _l(this->m_spinlock, other.m_spinlock);
		this->m_pressedButtons = std::move(other.m_pressedButtons);
		return *this;
	}

private:
	// unordered_set gives O(1) insert/erase/lookup vs the old O(n) linear-scan vector.
	// At typical button counts (0-10 simultaneous presses) the hash overhead is negligible
	// compared to the savings from avoiding repeated linear scans in the input polling loop.
	std::unordered_set<uint32> m_pressedButtons;
	mutable FSpinlock m_spinlock;
};

struct ControllerState
{
	// when does a axis counts as pressed
	constexpr static float kAxisThreshold = 0.1f;

	// on the real console the stick x or y values never really reach 0.0 if one of the axis is moved
	// some games rely on this due to incorrectly checking if the stick is tilted via if (vstick.x != 0 && vstick.y != 0)
	// here we simulate a slight bias if the axis is almost perfectly centered
	constexpr static float kMinAxisValue = 0.0000001f;

	// [-1; 1]
	glm::vec2 axis{ };
	glm::vec2 rotation{ };
	glm::vec2 trigger{ };

	ControllerButtonState buttons{};

	uint64 last_state = 0;

	bool operator==(const ControllerState& other) const;
	bool operator!=(const ControllerState& other) const
	{
		return !(*this == other);
	}
};
