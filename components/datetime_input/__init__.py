import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import smart_display
from esphome.components.lvgl.defines import add_define
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

datetime_input_ns = cg.esphome_ns.namespace("datetime_input")
DatetimeInput = datetime_input_ns.class_("DatetimeInput", cg.Component)

def require_dropdown(config):
    add_define("LV_USE_DROPDOWN")
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema({cv.GenerateID(): cv.declare_id(DatetimeInput)}).extend(cv.COMPONENT_SCHEMA),
    require_dropdown,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
