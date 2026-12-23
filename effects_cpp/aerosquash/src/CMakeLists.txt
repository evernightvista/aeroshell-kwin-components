#######################################
# Effect

set(aerosquash_SOURCES
    squash.cpp
    main.cpp
)

kconfig_add_kcfg_files(aerosquash_SOURCES
    squashconfig.kcfgc
)

add_library(aerosquash MODULE ${aerosquash_SOURCES})

#kwin_add_builtin_effect(squash ${squash_SOURCES})
target_link_libraries(aerosquash PRIVATE
    KF6::CoreAddons
    KF6::ConfigGui
    KWin::kwin
)

#######################################
# Config
set(kwin_aerosquash_config_SRCS squash_config.cpp)
ki18n_wrap_ui(kwin_aerosquash_config_SRCS squash_config.ui)
kconfig_add_kcfg_files(kwin_aerosquash_config_SRCS squashconfig.kcfgc)
qt_add_dbus_interface(kwin_aerosquash_config_SRCS ${KWIN_EFFECTS_INTERFACE} kwineffects_interface)

#kwin_add_effect_config(kwin_aerosquash_config ${kwin_aerosquash_config_SRCS})

add_library(kwin_aerosquash_config MODULE ${kwin_aerosquash_config_SRCS})
target_link_libraries(kwin_aerosquash_config
    KF6::KCMUtils
    KF6::CoreAddons
    KF6::I18n
    Qt6::DBus
    KF6::WindowSystem
    #KWinEffectsInterface
)

install(TARGETS aerosquash DESTINATION ${KDE_INSTALL_PLUGINDIR}/kwin/effects/plugins)
install(TARGETS kwin_aerosquash_config DESTINATION ${KDE_INSTALL_PLUGINDIR}/kwin/effects/configs)