# Neverball

## Dedicated Game Network Support

> [!NOTE]
> It is recommended to use the dedicated game network support for the better experiences.

ℹ️ *For information on how to build the game with dedicated game network support on Windows and Linux, see instructions in the source file in the source archive.*

To use it, first make sure you've set up all the Wi-Fi or Ethernet in your kernel. Ethernet is best recommended for this server. Once this is done, you'll need to find out your server's IP address like this:

**RPI5**

    $ ip a
    1: eth0: <BROADCAST,MULTICAST,UP,LOWER_UP> mtu 1500 qdisc
    pfifo_fast state UP group default qlen 1000
        link/ether d8:3a:dd:b9:36:cc brd ff:ff:ff:ff:ff:ff
        inet 192.168.8.246/24 brd 192.168.8.255 scope global
    noprefixroute eth0
           valid_lft forever preferred_lft forever

**Ubuntu OCI**

    $ ip a
    1: ens3: <BROADCAST,MULTICAST,UP,LOWER_UP> mtu 9000 qdisc
    pfifo_fast state UP group default qlen 1000
        link/ether 02:00:17:00:d7:c3 brd ff:ff:ff:ff:ff:ff
        altname enp0s3
        inet 10.0.0.199/24 brd 10.0.0.255 scope global ens3
           valid_lft forever preferred_lft forever

**Windows PC**

    C:\>ping 192.168.8.246

    Ping wird ausgeführt für 192.168.8.246 mit 32 Bytes Daten:
    Antwort von 192.168.8.246: Bytes=32 Zeit=1ms TTL=64

    Ping-Statistik für 192.168.8.246:
        Pakete: Gesendet = 1, Empfangen = 1, Verloren = 0
        (0% Verlust),
    Ca. Zeitangaben in Millisek.:
        Minimum = 1ms, Maximum = 1ms, Mittelwert = 1ms

This IPv4 address must go in the neverballrc file as `dedicated_ipaddress 192.168.8.246` so that the game knows that there's a game network to be used.

Now, when you start the game everything will proceed normally but a background thread will trying to connect the internet. If not except the server, you'll need to reconfigure the router in order.

When connected to server, your client's network packet will instantly increase than previous one.

## Wiimote Support

> [!NOTE]
> This tilt driver was contributed by @nicolaschaufette in 2020 (see
> https://github.com/Neverball/neverball/pull/201), so it likely
> works better than `ENABLE_TILT=wii`.

You'll likely need this to compile the driver:

Lib | URL
----|----
wiiuse | https://github.com/wiiuse/wiiuse

Here are the `neverballrc` options recognized by the tilt driver:

* `wiimote_pitch_sensitivity 100`\
`wiimote_roll_sensitivity 100`

    Set to higher than `100` to increase sensitivity, and lower than `100` to
    decrease it.

* `wiimote_invert_pitch 0`\
`wiimote_invert_roll 0`

    Invert an axis.

* `wiimote_smooth_alpha 50`

    A smoothing factor passed to the Wiiuse library to reduce jitter.

* `wiimote_hold_sideways 0`

    Set this to `1` to remap controls for a sideways orientation.
