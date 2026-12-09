/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Sylvain Mosnier
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/pwm/pwm_fake.h>
#include <zephyr/drivers/servo.h>
#include <zephyr/fff.h>
#include <zephyr/ztest.h>

DEFINE_FFF_GLOBALS;

static const struct device *const positional = DEVICE_DT_GET(DT_NODELABEL(positional_servo));
static const struct device *const continuous = DEVICE_DT_GET(DT_NODELABEL(continuous_servo));

/* The fake PWM runs at 1 GHz: one cycle is one nanosecond. */
static uint32_t last_pulse(uint32_t channel)
{
	zassert_true(fake_pwm_set_cycles_fake.call_count > 0, "PWM not set");
	zassert_equal(fake_pwm_set_cycles_fake.arg1_val, channel);

	return fake_pwm_set_cycles_fake.arg3_val;
}

static void servo_pwm_before(void *fixture)
{
	ARG_UNUSED(fixture);

	zassert_ok(servo_disable(positional));
	zassert_ok(servo_disable(continuous));
	RESET_FAKE(fake_pwm_set_cycles);
}

ZTEST(servo_pwm, test_position_maps_to_pulse)
{
	zassert_ok(servo_enable(positional));

	zassert_ok(servo_set_position(positional, -90000));
	zassert_equal(last_pulse(0), PWM_USEC(500));

	zassert_ok(servo_set_position(positional, 0));
	zassert_equal(last_pulse(0), PWM_USEC(1500));

	zassert_ok(servo_set_position(positional, 45000));
	zassert_equal(last_pulse(0), PWM_USEC(2000));

	zassert_ok(servo_set_position(positional, 90000));
	zassert_equal(last_pulse(0), PWM_USEC(2500));
}

ZTEST(servo_pwm, test_position_out_of_range)
{
	zassert_ok(servo_enable(positional));
	RESET_FAKE(fake_pwm_set_cycles);

	zassert_equal(servo_set_position(positional, -90001), -EINVAL);
	zassert_equal(servo_set_position(positional, 90001), -EINVAL);
	zassert_equal(fake_pwm_set_cycles_fake.call_count, 0);
}

ZTEST(servo_pwm, test_setpoint_applied_on_enable)
{
	zassert_ok(servo_set_position(positional, 0));
	zassert_equal(fake_pwm_set_cycles_fake.call_count, 0);

	zassert_ok(servo_enable(positional));
	zassert_equal(last_pulse(0), PWM_USEC(1500));
}

ZTEST(servo_pwm, test_disable_stops_pulse)
{
	zassert_ok(servo_set_position(positional, 0));
	zassert_ok(servo_enable(positional));

	zassert_ok(servo_disable(positional));
	zassert_equal(last_pulse(0), 0);
}

ZTEST(servo_pwm, test_fixed_mode)
{
	zassert_ok(servo_set_mode(positional, SERVO_MODE_POSITION));
	zassert_equal(servo_set_mode(positional, SERVO_MODE_VELOCITY), -ENOTSUP);
	zassert_equal(servo_set_velocity(positional, 0), -EPERM);

	zassert_ok(servo_set_mode(continuous, SERVO_MODE_VELOCITY));
	zassert_equal(servo_set_mode(continuous, SERVO_MODE_POSITION), -ENOTSUP);
	zassert_equal(servo_set_position(continuous, 0), -EPERM);
}

ZTEST(servo_pwm, test_velocity_maps_to_pulse)
{
	zassert_ok(servo_set_velocity(continuous, 0));
	zassert_ok(servo_enable(continuous));
	zassert_equal(last_pulse(1), PWM_USEC(1500));

	zassert_ok(servo_set_velocity(continuous, -360000));
	zassert_equal(last_pulse(1), PWM_USEC(1000));

	zassert_ok(servo_set_velocity(continuous, 180000));
	zassert_equal(last_pulse(1), PWM_USEC(1750));

	zassert_ok(servo_set_velocity(continuous, 360000));
	zassert_equal(last_pulse(1), PWM_USEC(2000));

	zassert_equal(servo_set_velocity(continuous, 360001), -EINVAL);
}

ZTEST_USER(servo_pwm, test_user_calls)
{
	if (IS_ENABLED(CONFIG_USERSPACE)) {
		zassert_true(k_is_user_context());
	}

	zassert_ok(servo_set_mode(positional, SERVO_MODE_POSITION));
	zassert_equal(servo_set_mode(positional, SERVO_MODE_VELOCITY), -ENOTSUP);
	zassert_equal(servo_set_velocity(positional, 0), -EPERM);
	zassert_ok(servo_set_position(positional, 0));
}

static void *servo_pwm_setup(void)
{
	k_object_access_all_grant(positional);
	k_object_access_all_grant(continuous);

	return NULL;
}

ZTEST_SUITE(servo_pwm, NULL, servo_pwm_setup, servo_pwm_before, NULL, NULL);
