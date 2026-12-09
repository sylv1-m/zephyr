/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Sylvain Mosnier
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT pwm_servo

#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/servo.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(servo_pwm, CONFIG_SERVO_LOG_LEVEL);

struct servo_pwm_config {
	struct pwm_dt_spec pwm;
	uint32_t min_pulse;
	uint32_t max_pulse;
	int32_t min_position;
	int32_t max_position;
	int32_t max_velocity;
	enum servo_mode mode;
};

struct servo_pwm_data {
	uint32_t pulse;
	bool has_setpoint;
	bool enabled;
};

static int servo_pwm_apply(const struct device *dev, uint32_t pulse)
{
	const struct servo_pwm_config *config = dev->config;
	struct servo_pwm_data *data = dev->data;

	if (data->enabled) {
		int ret = pwm_set_pulse_dt(&config->pwm, pulse);

		if (ret < 0) {
			return ret;
		}
	}

	data->pulse = pulse;
	data->has_setpoint = true;

	return 0;
}

static int servo_pwm_enable(const struct device *dev)
{
	const struct servo_pwm_config *config = dev->config;
	struct servo_pwm_data *data = dev->data;

	if (data->has_setpoint) {
		int ret = pwm_set_pulse_dt(&config->pwm, data->pulse);

		if (ret < 0) {
			return ret;
		}
	}

	data->enabled = true;

	return 0;
}

static int servo_pwm_disable(const struct device *dev)
{
	const struct servo_pwm_config *config = dev->config;
	struct servo_pwm_data *data = dev->data;
	int ret;

	ret = pwm_set_pulse_dt(&config->pwm, 0);
	if (ret < 0) {
		return ret;
	}

	data->enabled = false;

	return 0;
}

static int servo_pwm_set_mode(const struct device *dev, enum servo_mode mode)
{
	const struct servo_pwm_config *config = dev->config;

	return (mode == config->mode) ? 0 : -ENOTSUP;
}

static int servo_pwm_position_to_pulse(const struct servo_pwm_config *config, int32_t position,
				       uint32_t *pulse)
{
	int64_t offset;

	if ((position < config->min_position) || (position > config->max_position)) {
		return -EINVAL;
	}

	offset = ((int64_t)position - config->min_position) *
		 (config->max_pulse - config->min_pulse) /
		 ((int64_t)config->max_position - config->min_position);
	*pulse = config->min_pulse + (uint32_t)offset;

	return 0;
}

static int servo_pwm_velocity_to_pulse(const struct servo_pwm_config *config, int32_t velocity,
				       uint32_t *pulse)
{
	int64_t offset;

	if ((velocity < -config->max_velocity) || (velocity > config->max_velocity)) {
		return -EINVAL;
	}

	offset = ((int64_t)velocity + config->max_velocity) *
		 (config->max_pulse - config->min_pulse) / (2 * (int64_t)config->max_velocity);
	*pulse = config->min_pulse + (uint32_t)offset;

	return 0;
}

static int servo_pwm_set_setpoint(const struct device *dev, enum servo_mode mode, int32_t value)
{
	const struct servo_pwm_config *config = dev->config;
	uint32_t pulse;
	int ret;

	if (mode != config->mode) {
		return -EPERM;
	}

	if (mode == SERVO_MODE_POSITION) {
		ret = servo_pwm_position_to_pulse(config, value, &pulse);
	} else {
		ret = servo_pwm_velocity_to_pulse(config, value, &pulse);
	}

	if (ret < 0) {
		return ret;
	}

	return servo_pwm_apply(dev, pulse);
}

static int servo_pwm_init(const struct device *dev)
{
	const struct servo_pwm_config *config = dev->config;
	struct servo_pwm_data *data = dev->data;
	int ret;

	if (!pwm_is_ready_dt(&config->pwm)) {
		LOG_ERR("PWM device %s not ready", config->pwm.dev->name);
		return -ENODEV;
	}

	if (config->mode == SERVO_MODE_VELOCITY) {
		data->pulse = config->min_pulse + (config->max_pulse - config->min_pulse) / 2U;
		data->has_setpoint = true;
	}

	ret = pwm_set_pulse_dt(&config->pwm, 0);
	if (ret < 0) {
		LOG_ERR("Failed to stop PWM output (%d)", ret);
	}

	return ret;
}

static DEVICE_API(servo, servo_pwm_api) = {
	.enable = servo_pwm_enable,
	.disable = servo_pwm_disable,
	.set_mode = servo_pwm_set_mode,
	.set_setpoint = servo_pwm_set_setpoint,
};

#define SERVO_PWM_IS_CONTINUOUS(inst) DT_INST_NODE_HAS_PROP(inst, max_velocity)

#define SERVO_PWM_DEFINE(inst)                                                                     \
	BUILD_ASSERT(DT_INST_PROP(inst, min_pulse) < DT_INST_PROP(inst, max_pulse),                \
		     "min-pulse must be lower than max-pulse");                                    \
	BUILD_ASSERT(DT_INST_PROP(inst, min_position) < DT_INST_PROP(inst, max_position),          \
		     "min-position must be lower than max-position");                              \
	BUILD_ASSERT(DT_INST_PROP_OR(inst, max_velocity, 1) > 0, "max-velocity must be positive"); \
	BUILD_ASSERT(DT_INST_PROP(inst, max_pulse) <= DT_INST_PWMS_PERIOD(inst),                   \
		     "max-pulse must not exceed the PWM period");                                  \
                                                                                                   \
	static const struct servo_pwm_config servo_pwm_config_##inst = {                           \
		.pwm = PWM_DT_SPEC_INST_GET(inst),                                                 \
		.min_pulse = DT_INST_PROP(inst, min_pulse),                                        \
		.max_pulse = DT_INST_PROP(inst, max_pulse),                                        \
		.min_position = DT_INST_PROP(inst, min_position),                                  \
		.max_position = DT_INST_PROP(inst, max_position),                                  \
		.max_velocity = DT_INST_PROP_OR(inst, max_velocity, 0),                            \
		.mode = SERVO_PWM_IS_CONTINUOUS(inst) ? SERVO_MODE_VELOCITY : SERVO_MODE_POSITION, \
	};                                                                                         \
                                                                                                   \
	static struct servo_pwm_data servo_pwm_data_##inst;                                        \
                                                                                                   \
	DEVICE_DT_INST_DEFINE(inst, servo_pwm_init, NULL, &servo_pwm_data_##inst,                  \
			      &servo_pwm_config_##inst, POST_KERNEL, CONFIG_SERVO_INIT_PRIORITY,   \
			      &servo_pwm_api);

DT_INST_FOREACH_STATUS_OKAY(SERVO_PWM_DEFINE)
