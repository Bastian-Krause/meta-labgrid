DESCRIPTION = "Embedded systems control library for development, testing and installation"
HOMEPAGE = "https://github.com/labgrid-project"
LICENSE = "LGPL-2.1-or-later"
LIC_FILES_CHKSUM = "file://LICENSE;md5=c0e9407a08421b8c72f578433434f0bd"

# Runtime dependencies are chosen so that everything installed by this recipe
# works. Tools called by specific drivers (locally or via SSH) and dependencies
# of agents are up to the user, since they depend on the resources exported and
# the drivers used.

# labgrid's Python dependencies (pyproject.toml)
RDEPENDS:${PN} = " \
    python3-asyncio \
    python3-attrs \
    python3-grpcio \
    python3-grpcio-reflection \
    python3-jinja2 \
    python3-multiprocessing \
    python3-pexpect \
    python3-protobuf \
    python3-pyserial \
    python3-pytest \
    python3-pyudev \
    python3-pyusb \
    python3-pyyaml \
    python3-requests \
    python3-xmodem \
"

# Tools called by labgrid's installed code itself: the exporter (ser2net),
# SSH connection handling and file transfers (ssh with ControlMaster, scp,
# rsync), ManagedFile (coreutils' stat --format) and labgrid-client console
# (microcom, falls back to telnet; busybox's microcom is not compatible).
# The exporter also calls adb to export ADB devices, but adb is not available
# for the target.
RDEPENDS:${PN} += "coreutils openssh-scp openssh-ssh rsync ser2net"
RRECOMMENDS:${PN} = "microcom"

PACKAGECONFIG ??= "bound-connect graph"

# labgrid extras
PACKAGECONFIG[graph] = ",,,python3-graphviz"
PACKAGECONFIG[mqtt] = ",,,python3-paho-mqtt"

# Helpers, installed only if enabled. "raw-interface" requires meta-networking.
PACKAGECONFIG[bound-connect] = ",,,iproute2-ip socat sudo"
PACKAGECONFIG[raw-interface] = ",,,ethtool iproute2-ip sudo tcpdump tcpreplay"

SRC_URI = " \
    file://configuration.yaml \
    file://helpers.yaml \
    file://labgrid-exporter.service \
    file://labgrid-coordinator.service \
    file://environment \
    "

DEPENDS += "python3-setuptools-scm-native"

inherit python_setuptools_build_meta systemd

SYSTEMD_SERVICE:${PN} = "labgrid-exporter.service"
SYSTEMD_SERVICE:${PN}-coordinator = "labgrid-coordinator.service"

# Client/library access to the device via SSH as "root" user is assumed.
# Additional configuration (dedicated user and related sudoers config for
# password-less helpers usage) shall be done separately.
do_install:append() {
    install -d ${D}${sysconfdir}/labgrid
    install -m 0644 ${UNPACKDIR}/configuration.yaml ${D}${sysconfdir}/labgrid
    install -m 0644 ${UNPACKDIR}/environment ${D}${sysconfdir}/labgrid

    if ${@bb.utils.contains('PACKAGECONFIG', 'bound-connect', 'true', 'false', d)}; then
        install -d ${D}${sbindir}
        install -m 0755 ${S}/helpers/labgrid-bound-connect ${D}${sbindir}
    fi
    if ${@bb.utils.contains('PACKAGECONFIG', 'raw-interface', 'true', 'false', d)}; then
        install -d ${D}${sbindir}
        install -m 0755 ${S}/helpers/labgrid-raw-interface ${D}${sbindir}
        install -m 0644 ${UNPACKDIR}/helpers.yaml ${D}${sysconfdir}/labgrid
    fi

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/labgrid-exporter.service ${D}${systemd_system_unitdir}/
    install -m 0644 ${UNPACKDIR}/labgrid-coordinator.service ${D}${systemd_system_unitdir}/
}

PACKAGES =+ "${PN}-coordinator"
RDEPENDS:${PN}-coordinator = "${PN} python3-grpcio-channelz"

FILES:${PN}-coordinator += "${systemd_system_unitdir}/labgrid-coordinator.service /usr/bin/labgrid-coordinator"
FILES:${PN} += "${sysconfdir} ${systemd_system_unitdir}"
