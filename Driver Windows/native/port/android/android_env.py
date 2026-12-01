"""Locate a user-installed Android SDK/NDK; no SDK or binary is redistributed."""
import os
from pathlib import Path
import platform

NDK_VERSION = '28.2.13676358'

def sdk_dir():
    configured = os.environ.get('ANDROID_SDK_ROOT') or os.environ.get('ANDROID_HOME')
    if configured:
        path = Path(configured)
    else:
        choices = [Path.home()/'AppData/Local/Android/Sdk', Path.home()/'Android/Sdk', Path.home()/'Library/Android/sdk']
        path = next((p for p in choices if p.is_dir()), choices[0])
    if not path.is_dir():
        raise RuntimeError('Set ANDROID_SDK_ROOT to your installed Android SDK directory.')
    return path

def ndk_dir():
    path = Path(os.environ.get('ANDROID_NDK_HOME') or os.environ.get('ANDROID_NDK_ROOT') or sdk_dir()/'ndk'/NDK_VERSION)
    if not (path/'build/cmake/android.toolchain.cmake').is_file():
        raise RuntimeError('Install NDK '+NDK_VERSION+' or set ANDROID_NDK_HOME.')
    return path

def ndk_tool(name):
    host = {'Windows':'windows-x86_64','Linux':'linux-x86_64','Darwin':'darwin-x86_64'}[platform.system()]
    path = ndk_dir()/'toolchains/llvm/prebuilt'/host/'bin'/(name+('.exe' if os.name=='nt' else ''))
    if not path.is_file():
        raise RuntimeError('Android NDK tool not found: '+str(path))
    return path

def build_dir():
    root = Path(__file__).resolve().parents[2]
    return Path(os.environ.get('D1_ANDROID_BUILD', root/'port/android/build/cmake')).resolve()

