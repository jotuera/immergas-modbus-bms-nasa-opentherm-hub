"""TRIO HYDRO A26 gateway: the hub in series on T+ / T- between the A26 panel and the indoor unit's controller.

Every frame is passed on unchanged in both directions. Optionally (switch in the package) the gateway adds its own
reads - FC03 only, one in the silence after an A26 transaction - and keeps the values in a register table that template
sensors read with id(...).value(reg, scale, signed). The component has no write path.

Part of jotuera/immergas-modbus-bms-nasa-opentherm-hub - PolyForm Noncommercial 1.0.0 (c) 2026 JoTu.
"""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import CONF_ADDRESS, CONF_BAUD_RATE, CONF_COUNT, CONF_ID, CONF_INTERVAL

CODEOWNERS = ["@jotuera"]
DEPENDENCIES = ["uart"]
MULTI_CONF = False

CONF_PANEL_UART = "panel_uart"
CONF_UNIT_UART = "unit_uart"
CONF_FRAME_GAP = "frame_gap"
CONF_REPLY_TIMEOUT = "reply_timeout"
CONF_POLL_IDLE = "poll_idle"
CONF_POLL = "poll"
CONF_REGISTER = "register"

trio_gateway_ns = cg.esphome_ns.namespace("trio_gateway")
TrioGateway = trio_gateway_ns.class_("TrioGateway", cg.Component)

POLL_SCHEMA = cv.Schema(
    {
        cv.Required(CONF_REGISTER): cv.int_range(min=0, max=65535),
        # at most 32 registers: a gateway read must fit well inside the A26's ~300 ms of silence
        cv.Optional(CONF_COUNT, default=1): cv.int_range(min=1, max=32),
        cv.Optional(CONF_INTERVAL, default="30s"): cv.All(
            cv.positive_time_period_milliseconds, cv.Range(min=cv.TimePeriod(seconds=5))
        ),
    }
)


def _different_uarts(config):
    if config[CONF_PANEL_UART] == config[CONF_UNIT_UART]:
        raise cv.Invalid("panel_uart and unit_uart must be two different UARTs (two RS485 units)")
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(TrioGateway),
            cv.Required(CONF_PANEL_UART): cv.use_id(uart.UARTComponent),
            cv.Required(CONF_UNIT_UART): cv.use_id(uart.UARTComponent),
            # only for timing (the character length); the UARTs set the real speed
            cv.Optional(CONF_BAUD_RATE, default=19200): cv.int_range(min=1200, max=115200),
            # the controller's slave address: the gateway's own reads and the register table
            cv.Optional(CONF_ADDRESS, default=21): cv.int_range(min=1, max=247),
            # silence that ends a frame whose length is unknown (or broken)
            cv.Optional(CONF_FRAME_GAP, default="4ms"): cv.All(
                cv.positive_time_period_milliseconds, cv.Range(min=cv.TimePeriod(milliseconds=2))
            ),
            cv.Optional(CONF_REPLY_TIMEOUT, default="100ms"): cv.All(
                cv.positive_time_period_milliseconds, cv.Range(min=cv.TimePeriod(milliseconds=20), max=cv.TimePeriod(milliseconds=200))
            ),
            # wait after the end of an A26 transaction before a gateway read
            cv.Optional(CONF_POLL_IDLE, default="40ms"): cv.All(
                cv.positive_time_period_milliseconds,
                cv.Range(min=cv.TimePeriod(milliseconds=10), max=cv.TimePeriod(milliseconds=120)),
            ),
            cv.Optional(CONF_POLL, default=[]): cv.ensure_list(POLL_SCHEMA),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    _different_uarts,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_panel_uart(await cg.get_variable(config[CONF_PANEL_UART])))
    cg.add(var.set_unit_uart(await cg.get_variable(config[CONF_UNIT_UART])))
    # start + 8 data + parity / second stop + stop = 11 bits
    cg.add(var.set_char_us(int(11 * 1_000_000 / config[CONF_BAUD_RATE])))
    cg.add(var.set_address(config[CONF_ADDRESS]))
    cg.add(var.set_frame_gap_ms(config[CONF_FRAME_GAP]))
    cg.add(var.set_reply_timeout_ms(config[CONF_REPLY_TIMEOUT]))
    cg.add(var.set_poll_idle_ms(config[CONF_POLL_IDLE]))
    for block in config[CONF_POLL]:
        cg.add(var.add_poll_block(block[CONF_REGISTER], block[CONF_COUNT], block[CONF_INTERVAL]))
