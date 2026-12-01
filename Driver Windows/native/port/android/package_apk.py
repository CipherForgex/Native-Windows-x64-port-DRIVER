from pathlib import Path
import os,subprocess,zipfile
from android_env import sdk_dir, build_dir
root=Path(__file__).resolve().parents[2];os.chdir(root)
sdk=sdk_dir();bt=sdk/'build-tools'/os.environ.get('ANDROID_BUILD_TOOLS','35.0.0')
if not os.environ.get('JAVA_HOME'):raise SystemExit('Set JAVA_HOME to a JDK 17+ installation.')
java=Path(os.environ['JAVA_HOME'])/'bin';build=root/'port/android/build/apk';build.mkdir(parents=True,exist_ok=True)
exe='.exe' if os.name=='nt' else '';bat='.bat' if os.name=='nt' else ''
classes=build/'classes';classes.mkdir(exist_ok=True);dex=build/'dex';dex.mkdir(exist_ok=True)
env=dict(os.environ,JAVA_HOME=str(java.parent));env['PATH']=str(java)+os.pathsep+env['PATH']
def run(args): subprocess.run([str(x) for x in args],check=True,env=env)
sources=list((root/'port/android/deps/SDL/android-project/app/src/main/java').rglob('*.java'))+list((root/'port/android/app/src').rglob('*.java'))
run([java/('javac'+exe),'-encoding','UTF-8','-source','8','-target','8','-classpath',sdk/'platforms/android-35/android.jar','-d',classes,*sources])
jar=build/'app.jar'
run([java/('jar'+exe),'cf',jar,'-C',classes,'.'])
run([bt/('d8'+bat),'--lib',sdk/'platforms/android-35/android.jar','--min-api','28','--output',dex,jar])
apk=build/'unsigned.apk'
run([bt/('aapt2'+exe),'link','-I',sdk/'platforms/android-35/android.jar','--manifest',root/'port/android/app/AndroidManifest.xml','-o',apk])
with zipfile.ZipFile(apk,'a',compression=zipfile.ZIP_DEFLATED) as z:
 z.write(dex/'classes.dex','classes.dex')
 for f in ['libdriver.so','deps/SDL/libSDL2.so']:
  p=build_dir()/f;z.write(p,'lib/arm64-v8a/'+p.name)
aligned=build/'aligned.apk';run([bt/('zipalign'+exe),'-f','-p','4',apk,aligned])
key=root/'port/android/build/debug.keystore'
if not key.exists():run([java/('keytool'+exe),'-genkeypair','-keystore',key,'-storepass','android','-keypass','android','-alias','androiddebugkey','-keyalg','RSA','-keysize','2048','-validity','10000','-dname','CN=Android Debug,O=Android,C=US'])
final=build/'Driver1-Native-Android-dev.apk'
run([bt/('apksigner'+bat),'sign','--ks',key,'--ks-pass','pass:android','--out',final,aligned])
run([bt/('apksigner'+bat),'verify',final]);print(final)
