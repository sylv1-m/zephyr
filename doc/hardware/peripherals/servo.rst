.. _servo_api:

Servo
#####

The servo API drives motors that take a position or a velocity setpoint, such
as PWM hobby servos and continuous rotation servos. It is experimental.

Positions are in millidegrees and velocities in millidegrees per second. A
setpoint applies to the current mode only and never changes it; a setpoint
given while the servo is disabled is applied when it is enabled.

PWM servos
**********

The :dtcompatible:`pwm-servo` driver maps a position range linearly to a pulse
width range. Setting ``max-velocity`` makes it a continuous rotation servo,
whose pulse width maps to a velocity instead. A PWM servo has no feedback.

.. code-block:: devicetree

   servo: servo {
       compatible = "pwm-servo";
       pwms = <&pwm0 0 PWM_MSEC(20) PWM_POLARITY_NORMAL>;
       min-pulse = <PWM_USEC(500)>;
       max-pulse = <PWM_USEC(2500)>;
   };

API Reference
*************

.. doxygengroup:: servo_interface
