idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES task_a task_b task_c espressif__led_strip
)