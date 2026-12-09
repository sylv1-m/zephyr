/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Sylvain Mosnier
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @ingroup servo_interface
 * @brief Main header file for servo driver API.
 */

#ifndef ZEPHYR_INCLUDE_DRIVERS_SERVO_H_
#define ZEPHYR_INCLUDE_DRIVERS_SERVO_H_

#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Interfaces for servo motors.
 * @defgroup servo_interface Servo
 * @ingroup io_interfaces
 * @since 4.6
 * @version 0.1.0
 *
 * A servo is a motor driven by a position or a velocity setpoint, such as a
 * PWM hobby servo or a continuous rotation servo.
 *
 * Units:
 * - position: millidegrees (mdeg)
 * - velocity: millidegrees per second (mdeg/s)
 *
 * @{
 */

/**
 * @brief Control mode of a servo
 */
enum servo_mode {
	/** The setpoint is a position in mdeg */
	SERVO_MODE_POSITION,
	/** The setpoint is a velocity in mdeg/s */
	SERVO_MODE_VELOCITY,
};

/**
 * @def_driverbackendgroup{Servo,servo_interface}
 * @{
 */

/**
 * @brief Callback API to enable a servo.
 * See servo_enable() for argument description.
 */
typedef int (*servo_enable_t)(const struct device *dev);

/**
 * @brief Callback API to disable a servo.
 * See servo_disable() for argument description.
 */
typedef int (*servo_disable_t)(const struct device *dev);

/**
 * @brief Callback API to set the control mode.
 * See servo_set_mode() for argument description.
 */
typedef int (*servo_set_mode_t)(const struct device *dev, enum servo_mode mode);

/**
 * @brief Callback API to set the setpoint.
 * See servo_set_setpoint() for argument description.
 */
typedef int (*servo_set_setpoint_t)(const struct device *dev, enum servo_mode mode, int32_t value);

/**
 * @driver_ops{Servo}
 */
__subsystem struct servo_driver_api {
	/**
	 * @driver_ops_mandatory @copybrief servo_enable
	 */
	servo_enable_t enable;
	/**
	 * @driver_ops_mandatory @copybrief servo_disable
	 */
	servo_disable_t disable;
	/**
	 * @driver_ops_optional @copybrief servo_set_mode
	 */
	servo_set_mode_t set_mode;
	/**
	 * @driver_ops_mandatory @copybrief servo_set_setpoint
	 */
	servo_set_setpoint_t set_setpoint;
};

/** @} */

/**
 * @brief Enable a servo.
 *
 * The servo applies its setpoint and holds it.
 *
 * @param dev Servo device.
 *
 * @retval 0 Success.
 * @retval <0 Other negative errno code on failure.
 */
__syscall int servo_enable(const struct device *dev);

static inline int z_impl_servo_enable(const struct device *dev)
{
	return DEVICE_API_GET(servo, dev)->enable(dev);
}

/**
 * @brief Disable a servo.
 *
 * The servo stops driving its motor and can be moved by hand.
 *
 * @param dev Servo device.
 *
 * @retval 0 Success.
 * @retval <0 Other negative errno code on failure.
 */
__syscall int servo_disable(const struct device *dev);

static inline int z_impl_servo_disable(const struct device *dev)
{
	return DEVICE_API_GET(servo, dev)->disable(dev);
}

/**
 * @brief Set the control mode of a servo.
 *
 * The mode is never changed by a setpoint function. A servo with a single
 * mode accepts that mode only.
 *
 * @param dev Servo device.
 * @param mode Control mode.
 *
 * @retval 0 Success.
 * @retval -ENOTSUP The servo does not support @p mode.
 * @retval -ENOSYS The driver does not implement this function.
 * @retval <0 Other negative errno code on failure.
 */
__syscall int servo_set_mode(const struct device *dev, enum servo_mode mode);

static inline int z_impl_servo_set_mode(const struct device *dev, enum servo_mode mode)
{
	const struct servo_driver_api *api = DEVICE_API_GET(servo, dev);

	if (api->set_mode == NULL) {
		return -ENOSYS;
	}

	return api->set_mode(dev, mode);
}

/**
 * @brief Set the setpoint of a servo.
 *
 * @p mode gives the meaning of @p value and must be the current mode of the
 * servo. A setpoint given while the servo is disabled is applied when it is
 * enabled.
 *
 * @param dev Servo device.
 * @param mode Mode the setpoint applies to.
 * @param value Setpoint, in the unit of @p mode.
 *
 * @retval 0 Success.
 * @retval -EINVAL @p value is out of the servo range.
 * @retval -EPERM The servo is not in @p mode.
 * @retval <0 Other negative errno code on failure.
 */
__syscall int servo_set_setpoint(const struct device *dev, enum servo_mode mode, int32_t value);

static inline int z_impl_servo_set_setpoint(const struct device *dev, enum servo_mode mode,
					    int32_t value)
{
	return DEVICE_API_GET(servo, dev)->set_setpoint(dev, mode, value);
}

/**
 * @brief Set the position setpoint of a servo.
 *
 * Same as servo_set_setpoint() with @ref SERVO_MODE_POSITION.
 *
 * @param dev Servo device.
 * @param position Position in mdeg.
 *
 * @retval 0 Success.
 * @retval -EINVAL @p position is out of the servo range.
 * @retval -EPERM The servo is not in @ref SERVO_MODE_POSITION.
 * @retval <0 Other negative errno code on failure.
 */
static inline int servo_set_position(const struct device *dev, int32_t position)
{
	return servo_set_setpoint(dev, SERVO_MODE_POSITION, position);
}

/**
 * @brief Set the velocity setpoint of a servo.
 *
 * Same as servo_set_setpoint() with @ref SERVO_MODE_VELOCITY.
 *
 * @param dev Servo device.
 * @param velocity Velocity in mdeg/s.
 *
 * @retval 0 Success.
 * @retval -EINVAL @p velocity is out of the servo range.
 * @retval -EPERM The servo is not in @ref SERVO_MODE_VELOCITY.
 * @retval <0 Other negative errno code on failure.
 */
static inline int servo_set_velocity(const struct device *dev, int32_t velocity)
{
	return servo_set_setpoint(dev, SERVO_MODE_VELOCITY, velocity);
}

/** @} */

#ifdef __cplusplus
}
#endif

#include <zephyr/syscalls/servo.h>

#endif /* ZEPHYR_INCLUDE_DRIVERS_SERVO_H_ */
