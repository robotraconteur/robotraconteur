// Copyright 2011-2026 Wason Technology, LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//    http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

package com.robotraconteur;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

/**
 * Loads the RobotRaconteurJavaNative library.
 *
 * <p>The library is found in this order:</p>
 * <ol>
 * <li>The file named by the {@code com.robotraconteur.native.path} system property, if set.</li>
 * <li>A copy bundled in the jar under {@code com/robotraconteur/natives/<os>-<arch>/}, as in
 * the Maven Central jar. It is copied to a file and loaded with {@code System.load}. It is
 * preferred so that the native library always matches the classes in the jar.</li>
 * <li>{@code System.loadLibrary}, which searches {@code java.library.path}. This finds system
 * installs such as the Debian package, the build directory and the release zip.</li>
 * </ol>
 */
class RobotRaconteurNativeLoader
{
    private static final String NATIVE_PATH_PROPERTY = "com.robotraconteur.native.path";
    private static final String RESOURCE_ROOT = "/com/robotraconteur/natives/";

    public static void load()
    {
        String os = System.getProperty("os.name").toLowerCase();
        String arch = System.getProperty("os.arch").toLowerCase();
        String vendor = System.getProperty("java.vendor").toLowerCase();

        String explicitPath = System.getProperty(NATIVE_PATH_PROPERTY);
        if (explicitPath != null && explicitPath.length() > 0)
        {
            System.load(new File(explicitPath).getAbsolutePath());
            return;
        }

        if (vendor.indexOf("android") >= 0)
        {
            // The AAR places the library in the APK's native library directory
            System.loadLibrary("RobotRaconteurJavaNative-android");
            return;
        }

        String platform = null;
        List<String> names = new ArrayList<String>();

        if (os.indexOf("win") >= 0)
        {
            if (arch.equals("x86"))
            {
                platform = "windows-x86";
                names.add("RobotRaconteurJavaNative-win32");
            }
            else if (arch.equals("x86_64") || arch.equals("amd64"))
            {
                platform = "windows-x86_64";
                names.add("RobotRaconteurJavaNative-win64");
            }
        }
        else if (os.indexOf("linux") >= 0)
        {
            if (arch.equals("x86") || arch.equals("i386"))
            {
                platform = "linux-x86";
                names.add("RobotRaconteurJavaNative-linux32");
            }
            else if (arch.equals("x86_64") || arch.equals("amd64"))
            {
                platform = "linux-x86_64";
                names.add("RobotRaconteurJavaNative-linux64");
            }
            else if (arch.indexOf("aarch64") >= 0 || arch.indexOf("arm64") >= 0)
            {
                platform = "linux-aarch64";
                names.add("RobotRaconteurJavaNative-linux-arm64");
            }
            else if (arch.indexOf("arm") >= 0)
            {
                platform = "linux-arm";
                names.add("RobotRaconteurJavaNative-linux-arm");
                names.add("RobotRaconteurJavaNative-linux-armhf");
            }
        }
        else if (os.indexOf("mac") >= 0)
        {
            if (arch.equals("aarch64") || arch.equals("arm64"))
            {
                platform = "darwin-aarch64";
            }
            else
            {
                platform = "darwin-x86_64";
            }
            names.add("RobotRaconteurJavaNative-darwin");
        }

        if (names.isEmpty())
        {
            throw new RuntimeException("Could not find native library for platform " + os + " " + arch);
        }

        // Prefer the copy bundled in the jar. A library on java.library.path may be from a different
        // version, such as a system package, and would not match the classes in this jar.
        for (String name : names)
        {
            for (String fileName : libraryFileNames(name, os))
            {
                String resource = RESOURCE_ROOT + platform + "/" + fileName;
                byte[] data;
                try
                {
                    data = readResource(resource);
                }
                catch (IOException e)
                {
                    throw new RuntimeException("Could not read native library resource " + resource, e);
                }
                if (data == null)
                {
                    continue;
                }
                File file;
                try
                {
                    file = writeLibrary(data, fileName, os);
                }
                catch (IOException e)
                {
                    throw new RuntimeException("Could not extract native library " + resource, e);
                }
                System.load(file.getAbsolutePath());
                if (os.indexOf("win") < 0)
                {
                    // The loaded library stays mapped, so the file is not needed after loading.
                    // Windows cannot delete a loaded DLL, so it uses a reusable cache instead.
                    file.delete();
                }
                return;
            }
        }

        // No bundled copy: a system install, the build directory or the release zip
        UnsatisfiedLinkError loadError = null;
        for (String name : names)
        {
            try
            {
                System.loadLibrary(name);
                return;
            }
            catch (UnsatisfiedLinkError e)
            {
                if (loadError == null)
                {
                    loadError = e;
                }
            }
        }

        throw loadError;
    }

    private static List<String> libraryFileNames(String name, String os)
    {
        if (os.indexOf("win") >= 0)
        {
            return Arrays.asList(name + ".dll");
        }
        if (os.indexOf("mac") >= 0)
        {
            return Arrays.asList("lib" + name + ".jnilib", "lib" + name + ".dylib");
        }
        return Arrays.asList("lib" + name + ".so");
    }

    private static byte[] readResource(String resource) throws IOException
    {
        InputStream in = RobotRaconteurNativeLoader.class.getResourceAsStream(resource);
        if (in == null)
        {
            return null;
        }
        return readAll(in);
    }

    private static byte[] readFile(File file) throws IOException
    {
        return readAll(new FileInputStream(file));
    }

    private static byte[] readAll(InputStream in) throws IOException
    {
        try
        {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buf = new byte[65536];
            int n;
            while ((n = in.read(buf)) > 0)
            {
                out.write(buf, 0, n);
            }
            return out.toByteArray();
        }
        finally
        {
            in.close();
        }
    }

    private static File writeLibrary(byte[] data, String fileName, String os) throws IOException
    {
        if (os.indexOf("win") >= 0)
        {
            // A DLL cannot be deleted while it is loaded, so a temporary copy would be left behind on
            // every run. Cache it instead, keyed by content hash, in the user's own local app data
            // directory, which other users cannot write to.
            String localAppData = System.getenv("LOCALAPPDATA");
            if (localAppData != null && localAppData.length() > 0)
            {
                File dir = new File(localAppData,
                                    "RobotRaconteur" + File.separator + "native" + File.separator + sha256(data));
                File file = new File(dir, fileName);
                if (file.isFile() && Arrays.equals(readFile(file), data))
                {
                    return file;
                }
                if (dir.isDirectory() || dir.mkdirs())
                {
                    File tmp = File.createTempFile("RobotRaconteurJavaNative", ".tmp", dir);
                    writeFile(tmp, data);
                    if (tmp.renameTo(file) || (file.isFile() && Arrays.equals(readFile(file), data)))
                    {
                        tmp.delete();
                        return file;
                    }
                    tmp.delete();
                }
            }
        }

        int dot = fileName.lastIndexOf('.');
        File file = File.createTempFile(fileName.substring(0, dot) + "-", fileName.substring(dot));
        file.deleteOnExit();
        writeFile(file, data);
        return file;
    }

    private static void writeFile(File file, byte[] data) throws IOException
    {
        OutputStream out = new FileOutputStream(file);
        try
        {
            out.write(data);
        }
        finally
        {
            out.close();
        }
    }

    private static String sha256(byte[] data)
    {
        try
        {
            byte[] digest = MessageDigest.getInstance("SHA-256").digest(data);
            StringBuilder sb = new StringBuilder();
            for (byte b : digest)
            {
                sb.append(String.format("%02x", b & 0xff));
            }
            return sb.toString();
        }
        catch (NoSuchAlgorithmException e)
        {
            throw new RuntimeException(e);
        }
    }
}
