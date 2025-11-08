"""Template app for badge applications. Copy this file and update to implement your own app."""

import uasyncio as aio  # type: ignore

from apps.base_app import BaseApp
from apps.chat import ChatApp, TEXT_CHAT
from hardware.datafile import Config
from net.net import register_receiver, send, BROADCAST_ADDRESS
from net.protocols import Protocol, NetworkFrame
from ui.page import Page
#import ui.styles as styles
#import lvgl

"""
All protocols must be defined in their apps with unique ports. Ports must fit in uint8.
Try to pick a protocol ID that isn't in use yet; good luck.
Structdef is the struct library format string. This is a subset of cpython struct.
https://docs.micropython.org/en/latest/library/struct.html
"""
# NEW_PROTOCOL = Protocol(port=<PORT>, name="<NAME>", structdef="!")

APEX_TWIN_I2C_ADDR = 0x69

MODE_NAMETAG = 0
MODE_CHAT = 1


class ApexTwinApp(BaseApp):
    """Define a new app to run on the badge."""

    def __init__(self, name: str, badge):
        """ Define any attributes of the class in here, after super().__init__() is called.
            self.badge will be available in the rest of the class methods for accessing the badge hardware.
            If you don't have anything else to add, you can delete this method.
        """
        super().__init__(name, badge)

        # We need to hook into a few apps; cache the apps we find
        self._chat_app: ChatApp = None

        # Display the username by default
        nametag = self.badge.config.get('nametag', b'APEXTWIN ** APEXTWIN ** APEXTWIN')
        self.write_to_twin(nametag)

        # Hook the configuration object for updates to the nametag
        config_set = Config.set
        def hook_config_set(cfg, name, value):
            config_set(cfg, name, value)
            if name == 'nametag':
                self.write_to_twin(value.strip("\0"))
        Config.set = hook_config_set

        # You can also set the sleep time when running in the foreground or background. Uncomment and update.
        # Remember to make background sleep longer so this app doesn't interrupt other processing.
        # self.foreground_sleep_ms = 10
        # self.background_sleep_ms = 1000

    def write_to_twin(self, buffer: bytes | str):
        """Display a message on the Apex Twin."""
        if APEX_TWIN_I2C_ADDR in self.badge.sao_i2c.scan():
            try:
                if isinstance(buffer, str):
                    buffer = buffer.encode('ascii')
                buffer = buffer.upper()[:32]
                buffer += b' ' * (32 - len(buffer))
                self.badge.sao_i2c.writeto_mem(APEX_TWIN_I2C_ADDR, 0, buffer)
            except:
                print('Failed to update Apex Twin')

    @property
    def chat_app(self) -> ChatApp:
        if self._chat_app is None:
            for app in self.all_apps:
                if isinstance(app, ChatApp):
                    self._chat_app = app
        return self._chat_app

    @property
    def chat_active_channel(self) -> int:
        if hasattr(self.chat_app, "active_channel"):
            return self.chat_app.active_channel
        return 901

    def on_chat_message(self, message: NetworkFrame):
        """Callback handler for TEXT_CHAT messages."""
        channel_num, source_alias, text = message.payload
        source = source_alias.strip(b"\0") or message.source.hex()
        content = text.strip(b"\0")

        # TODO: We could make the Apex Twin monitor a secondary channel...
        if channel_num == self.chat_active_channel:
            self.write_to_twin(f"{source}: {content}")

    def start(self):
        """Register the app with the system."""
        super().start()
        register_receiver(TEXT_CHAT, self.on_chat_message)

    def run_foreground(self):
        """ Run one pass of the app's behavior when it is in the foreground (has keyboard input and control of the screen).
            You do not need to loop here, and the app will sleep for at least self.foreground_sleep_ms milliseconds between calls.
            Don't block in this function, for it will block reading the radio and keyboard.
            If the app only runs in the background, you can delete this method.
        """
        ## Co-op multitasking: all you have to do is get out
        if self.badge.keyboard.f5():
            self.badge.display.clear()
            self.switch_to_background()

    def run_background(self):
        """ App behavior when running in the background.
            You do not need to loop here, and the app will sleep for at least self.background_sleep_ms milliseconds between calls.
            Don't block in this function, for it will block reading the radio and keyboard.
            If the app only does things when running in the foreground, you can delete this method.
        """
        super().run_background()

    def switch_to_foreground(self):
        """ Set the app as the active foreground app.
            This will be called by the Menu when the app is selected.
            Any one-time logic to run when the app comes to the foreground (such as setting up the screen) should go here.
            If you don't have special transition logic, you can delete this method.
        """
        super().switch_to_foreground()
        self.p = Page()
        ## Note this order is important: it renders top to bottom that the "content" section expands to fill empty space
        ## If you want to go fully clean-slate, you can draw straight onto the p.scr object, which should fit the full screen.
        self.p.create_infobar(["Apex Twin", "You can just do things"])
        self.p.create_content()
        self.p.create_menubar(["", "", "", "", "Home"])
        self.p.replace_screen()

    def switch_to_background(self):
        """ Set the app as a background app.
            This will be called when the app is first started in the background and when it stops being in the foreground.
            If you don't have special transition logic, you can delete this method.
        """
        self.p = None
        super().switch_to_background()
