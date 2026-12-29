# Builds the Maven Central bundle for the Java and Android artifacts from the CI artifacts
#
# com.robotraconteur:robotraconteur is the desktop jar. It holds the Java classes and the native library for each
# desktop platform, under com/robotraconteur/natives/<os>-<arch>/, which RobotRaconteurNativeLoader extracts.
# com.robotraconteur:robotraconteur-android is the AAR with the native library for each Android ABI.
#
# The bundle is written unsigned, with md5 and sha1 checksums. after_publish_release.yml adds the GPG signatures
# and uploads it to the Central Portal, so the signing key is only used by the release workflow.

import hashlib
import shutil
import tempfile
import zipfile
from pathlib import Path

asset_dir = Path("artifacts/main")
maven_dir = Path("robotraconteur/packaging/maven")
android_aar_dir = Path("robotraconteur/packaging/android_aar")
group_path = "com/robotraconteur"

desktop_natives = [
    ("windows-x86", "out-win-x86/Java/RobotRaconteurJavaNative-win32.dll"),
    ("windows-x86_64", "out-win-x64/Java/RobotRaconteurJavaNative-win64.dll"),
    ("linux-x86_64", "out-java-natives-linux-x86_64/libRobotRaconteurJavaNative-linux64.so"),
    ("linux-aarch64", "out-java-natives-linux-aarch64/libRobotRaconteurJavaNative-linux-arm64.so"),
    ("darwin-x86_64", "out-osx-x64/Java/libRobotRaconteurJavaNative-darwin.jnilib"),
    ("darwin-aarch64", "out-java-natives-darwin-aarch64/libRobotRaconteurJavaNative-darwin.jnilib"),
]

android_abis = ["x86", "x86_64", "armeabi-v7a", "arm64-v8a"]

sources_jar = asset_dir / "out-java-sources-javadoc/RobotRaconteur-sources.jar"
javadoc_jar = asset_dir / "out-java-sources-javadoc/RobotRaconteur-javadoc.jar"


def build_desktop_jar(out_path):
    with zipfile.ZipFile(asset_dir / "out-win-x86/Java/RobotRaconteur.jar") as src, \
            zipfile.ZipFile(out_path, "w", zipfile.ZIP_DEFLATED) as dst:
        for item in src.infolist():
            if item.filename.startswith(group_path + "/natives/"):
                continue
            dst.writestr(item, src.read(item.filename))
        for platform, native in desktop_natives:
            native_path = asset_dir / native
            dst.write(native_path, arcname=f"{group_path}/natives/{platform}/{native_path.name}")


def build_aar(out_path):
    with zipfile.ZipFile(out_path, "w", zipfile.ZIP_DEFLATED) as zip:
        zip.write(android_aar_dir / "AndroidManifest.xml", arcname="AndroidManifest.xml")
        zip.write(android_aar_dir / "R.txt", arcname="R.txt")
        zip.write(android_aar_dir / "aar-metadata.properties",
                  arcname="META-INF/com/android/build/gradle/aar-metadata.properties")
        zip.write(asset_dir / "out-android-x86_64/Java/RobotRaconteurAndroid.jar", arcname="classes.jar")
        for abi in android_abis:
            zip.write(asset_dir / f"out-android-{abi}/Java/libRobotRaconteurJavaNative-android.so",
                      arcname=f"jni/{abi}/libRobotRaconteurJavaNative-android.so")


def write_checksums(path):
    data = path.read_bytes()
    for algorithm in ("md5", "sha1"):
        Path(f"{path}.{algorithm}").write_text(hashlib.new(algorithm, data).hexdigest())


def stage_artifact(stage_dir, artifact_id, version, packaging, build_main):
    artifact_dir = stage_dir / group_path / artifact_id / version
    artifact_dir.mkdir(parents=True)
    base = artifact_dir / f"{artifact_id}-{version}"

    pom = (maven_dir / f"{artifact_id}.pom.in").read_text().replace("@{VERSION}", version)
    files = [Path(f"{base}.pom"), Path(f"{base}.{packaging}"),
             Path(f"{base}-sources.jar"), Path(f"{base}-javadoc.jar")]
    files[0].write_text(pom)
    build_main(files[1])
    shutil.copyfile(sources_jar, files[2])
    shutil.copyfile(javadoc_jar, files[3])

    for f in files:
        write_checksums(f)


def main():
    version = (asset_dir / "out-win-x86/rrversion.txt").read_text().strip()

    Path("distfiles").mkdir(exist_ok=True)
    bundle_path = Path(f"distfiles/RobotRaconteur-{version}-maven-central-bundle.zip")

    with tempfile.TemporaryDirectory() as tmp:
        stage_dir = Path(tmp)
        stage_artifact(stage_dir, "robotraconteur", version, "jar", build_desktop_jar)
        stage_artifact(stage_dir, "robotraconteur-android", version, "aar", build_aar)

        with zipfile.ZipFile(bundle_path, "w", zipfile.ZIP_DEFLATED) as bundle:
            for f in sorted(stage_dir.rglob("*")):
                if f.is_file():
                    bundle.write(f, arcname=f.relative_to(stage_dir).as_posix())
                    print(f.relative_to(stage_dir).as_posix())

    print(f"Wrote {bundle_path}")


if __name__ == "__main__":
    main()
