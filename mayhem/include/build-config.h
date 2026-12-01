// Hand-written stand-in for the CMake-generated build-config.h (build-config.h.cmake), used by the
// fuzz build of jlib (mayhem/build.sh). Paths are inert: harnesses never install or read them.
#ifndef BUILD_CONFIG_H
#define BUILD_CONFIG_H
#define PREFIX "/opt/HPCCSystems"
#define EXEC_PREFIX "/var"
#define CONFIG_PREFIX "/etc"
#define DIR_NAME "HPCCSystems"
#define INSTALL_DIR "/opt/HPCCSystems"
#define LIB_DIR "lib"
#define EXEC_DIR "bin"
#define COMPONENTFILES_DIR "componentfiles"
#define CONFIG_DIR "/etc/HPCCSystems"
#define CONFIG_SOURCE_DIR "/etc/HPCCSystems/source"
#define ADMIN_DIR "sbin"
#define PLUGINS_DIR "plugins"
#define RUNTIME_DIR "/var/lib/HPCCSystems"
#define HOME_DIR "/home"
#define LOCK_DIR "/var/lock/HPCCSystems"
#define PID_DIR "/var/run/HPCCSystems"
#define LOG_DIR "/var/log/HPCCSystems"
#define RUNTIME_USER "hpcc"
#define ENV_XML_FILE "environment.xml"
#define ENV_CONF_FILE "environment.conf"
#define BUILD_TAG "community_10.9.0-trunk0"
#define BUILD_VERSION_MAJOR 10
#define BUILD_VERSION_MINOR 9
#define BUILD_VERSION_POINT 0
#define BUILD_MATURITY "trunk"
#define BUILD_TAG_TIMESTAMP "2026-01-01T00:00:00Z"
#define BASE_BUILD_TAG "community_10.9.0-trunk0"
#endif
