/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Sylvain Mosnier
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/drivers/servo.h>
#include <zephyr/internal/syscall_handler.h>

static inline int z_vrfy_servo_enable(const struct device *dev)
{
	K_OOPS(K_SYSCALL_DRIVER_SERVO(dev, enable));
	return z_impl_servo_enable(dev);
}
#include <zephyr/syscalls/servo_enable_mrsh.c>

static inline int z_vrfy_servo_disable(const struct device *dev)
{
	K_OOPS(K_SYSCALL_DRIVER_SERVO(dev, disable));
	return z_impl_servo_disable(dev);
}
#include <zephyr/syscalls/servo_disable_mrsh.c>

static inline int z_vrfy_servo_set_mode(const struct device *dev, enum servo_mode mode)
{
	K_OOPS(K_SYSCALL_OBJ(dev, K_OBJ_DRIVER_SERVO));
	return z_impl_servo_set_mode(dev, mode);
}
#include <zephyr/syscalls/servo_set_mode_mrsh.c>

static inline int z_vrfy_servo_set_setpoint(const struct device *dev, enum servo_mode mode,
					    int32_t value)
{
	K_OOPS(K_SYSCALL_DRIVER_SERVO(dev, set_setpoint));
	return z_impl_servo_set_setpoint(dev, mode, value);
}
#include <zephyr/syscalls/servo_set_setpoint_mrsh.c>
