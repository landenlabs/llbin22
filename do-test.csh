#!/bin/tcsh -f
#
# Test encrypt/decrypt, including -key and -ext options.
#   do-test.csh [path-to-llbin22]
# Exit status is 0 if all tests pass, else 1.

set nonomatch
cd `dirname $0`
set root=`pwd`

# Build with:  xcodebuild -scheme llbin22 -configuration Release build
set llbin22=$root/DerivedData/Build/Products/Release/llbin22
if ($#argv > 0) set llbin22=$1
if ("$llbin22" !~ /*) set llbin22=$cwd/$llbin22

if (! -x "$llbin22" || -d "$llbin22") then
    echo "ERROR - program not found: $llbin22"
    exit 1
endif
if (! -d test-org) unzip -q test-org.zip
if (! -e test-org/test.csh) then
    echo "ERROR - missing test files in test-org"
    exit 1
endif

echo "Testing $llbin22"
set org=$root/test-org
set run=$root/test-run
set log=$run/log.txt
set failCnt=0
rm -rf $run
mkdir $run

# Encrypt a fresh copy of the test files, one directory per set of options.
foreach dir ( nokey hello world ext extnodot wrongkey missingkey )
    mkdir $run/$dir
    cp $org/test.* $run/$dir/
end
cd $run
"$llbin22" -encrypt nokey >>& $log
"$llbin22" -key=hello -encrypt hello >>& $log
"$llbin22" -key=world -encrypt world >>& $log
"$llbin22" -key=hello -ext=.hello -encrypt ext >>& $log
"$llbin22" -key=hello -ext=hello -encrypt extnodot >>& $log
"$llbin22" -key=hello -encrypt wrongkey >>& $log
"$llbin22" -key=hello -encrypt missingkey >>& $log

set orgFiles=( $org/test.* )

echo "--- Files are renamed to the encrypted extension"
foreach item ( nokey:b22 hello:b22 world:b22 ext:hello extnodot:hello )
    set part=( `echo $item | tr ':' ' '` )
    set cnt=`ls $part[1] | grep -c "[.]$part[2]"'$'`
    set all=`ls $part[1] | wc -l`
    if ($cnt == $#orgFiles && $all == $#orgFiles) then
        echo "  pass  $part[1] has $cnt .$part[2] files"
    else
        echo "  FAIL  $part[1] has $cnt .$part[2] files of $all, expected $#orgFiles"
        @ failCnt++
    endif
end

echo "--- Key changes the encrypted data"
foreach pair ( nokey:hello nokey:world hello:world )
    set part=( `echo $pair | tr ':' ' '` )
    set same=0
    foreach foo ( $part[1]/* )
        cmp -s $foo $part[2]/$foo:t
        if ($status != 1) @ same++
    end
    if ($same == 0) then
        echo "  pass  $part[1] and $part[2] differ"
    else
        echo "  FAIL  $part[1] and $part[2], $same files same or missing"
        @ failCnt++
    endif
end

echo "--- Decrypt ignores files with a different extension"
"$llbin22" -key=hello -decrypt ext >>& $log
set cnt=`ls ext | grep -c '[.]hello$'`
if ($cnt == $#orgFiles) then
    echo "  pass  .hello files ignored without -ext"
else
    echo "  FAIL  only $cnt .hello files remain"
    @ failCnt++
endif

"$llbin22" -decrypt nokey >>& $log
"$llbin22" -key=hello -decrypt hello >>& $log
"$llbin22" -key=world -decrypt world >>& $log
"$llbin22" -key=hello -ext=.hello -decrypt ext >>& $log
"$llbin22" -key=hello -ext=hello -decrypt extnodot >>& $log
"$llbin22" -key=world -decrypt wrongkey >>& $log
"$llbin22" -decrypt missingkey >>& $log

echo "--- Decrypt restores original (same key), or does not (wrong or missing key)"
foreach item ( nokey:0 hello:0 world:0 ext:0 extnodot:0 wrongkey:1 missingkey:1 )
    set part=( `echo $item | tr ':' ' '` )
    set bad=0
    foreach foo ( $orgFiles )
        cmp -s $foo $part[1]/$foo:t
        if ($status != $part[2]) then
            echo "        unexpected result for $part[1]/$foo:t"
            @ bad++
        endif
    end
    if ($bad == 0) then
        echo "  pass  $part[1]"
    else
        echo "  FAIL  $part[1], $bad files"
        @ failCnt++
    endif
end

echo "--- File size changes the key stream"
# a and b start with the same data but differ in size, c is a copy of a.
# Without a key the start of a and b must encrypt the same.
foreach dir ( size sizenokey )
    mkdir $dir
    cp $org/test.csh $dir/a.csh
    cat $org/test.csh $org/test.csv > $dir/b.csh
    cp $org/test.csh $dir/c.csh
end
"$llbin22" -key=hello -encrypt size >>& $log
"$llbin22" -encrypt sizenokey >>& $log
foreach dir ( size sizenokey )
    foreach foo ( a b )
        head -c 1024 $dir/$foo.hct.b22 > $dir.$foo.start
    end
end
cmp -s size.a.start size.b.start
set diffSize=$status
cmp -s size/a.hct.b22 size/c.hct.b22
set sameSize=$status
cmp -s sizenokey.a.start sizenokey.b.start
set noKey=$status
"$llbin22" -key=hello -decrypt size >>& $log
cmp -s $org/test.csh size/a.csh
set restoreA=$status
cat $org/test.csh $org/test.csv | cmp -s - size/b.csh
set restoreB=$status
if ($diffSize == 1 && $sameSize == 0 && $noKey == 0 && $restoreA == 0 && $restoreB == 0) then
    echo "  pass  size"
else
    echo "  FAIL  size, diffSize=$diffSize sameSize=$sameSize noKey=$noKey restore=$restoreA,$restoreB, expected 1 0 0 0,0"
    @ failCnt++
endif

echo "--- Uppercase extension is restored"
mkdir upper
foreach ext ( csh html json png )
    cp $org/test.$ext upper/BIG.`echo $ext | tr a-z A-Z`
end
"$llbin22" -key=hello -encrypt upper >>& $log
set cnt=`ls upper | grep -c '[.]b22$'`
"$llbin22" -key=hello -decrypt upper >>& $log
set bad=0
foreach ext ( csh html json png )
    cmp -s $org/test.$ext upper/BIG.$ext
    if ($status != 0) then
        echo "        not restored BIG.$ext"
        @ bad++
    endif
end
if ($cnt == 4 && $bad == 0) then
    echo "  pass  upper"
else
    echo "  FAIL  upper, $cnt of 4 encrypted, $bad not restored"
    @ failCnt++
endif

echo "--- Hide and unhide names with a text key"
# Each test:  options to apply : options to reverse : should the files be restored
set key="-key=hello World"
set num=0
foreach item ( -hide:-unhide:0 \
        -encrypt,-hide:-decrypt,-unhide:0 \
        -hide,-encrypt:-unhide,-decrypt:0 \
        -encrypt,-hide,-ext=.xyz:-decrypt,-unhide,-ext=.xyz:0 \
        -encrypt,-hide:-decrypt:1 \
        -encrypt,-hide:-decrypt,-unhide,-key=wrong:1 \
        -hide:-unhide,-key=wrong:1 )
    set part=( `echo $item | tr ':' ' '` )
    @ num++
    set dir=hide$num
    mkdir $dir
    cp $org/test.* $dir/
    "$llbin22" "$key" `echo $part[1] | tr ',' ' '` $dir/test.* >>& $log
    set hid=`ls $dir | grep -c '^#_'`
    set plain=`ls $dir | grep -c test`
    ls $dir > $dir.before
    "$llbin22" "$key" `echo $part[2] | tr ',' ' '` $dir >>& $log
    ls $dir > $dir.after
    if ($part[3] == 0) then
        diff -r $org $dir | grep -v "^Only in ${org}: " > $dir.diff
        set cnt=`ls $dir/test.* | wc -l`
        test ! -s $dir.diff -a $cnt -eq $#orgFiles
    else
        cmp -s $dir.before $dir.after
    endif
    set result=$status
    if ($hid == $#orgFiles && $plain == 0 && $result == 0) then
        echo "  pass  $part[1] then $part[2]"
    else
        echo "  FAIL  $part[1] then $part[2], hidden=$hid plain=$plain result=$result"
        @ failCnt++
    endif
end

echo "--- Hide in separate steps, and directories"
mkdir steps1 steps2 tree
cp $org/test.* steps1/
cp $org/test.* steps2/
cp -R $org/dir1 tree/
"$llbin22" "$key" -encrypt steps1 >>& $log
"$llbin22" "$key" -hide steps1 >>& $log
"$llbin22" "$key" -decrypt -unhide steps1 >>& $log
"$llbin22" "$key" -hide steps2 >>& $log
"$llbin22" "$key" -encrypt steps2 >>& $log
"$llbin22" "$key" -decrypt -unhide steps2 >>& $log
"$llbin22" "$key" -encrypt -hide -hideDir tree >>& $log
set plain=`find tree | grep -c -e dir1 -e sub -e file`
"$llbin22" "$key" -decrypt -unhide -unhideDir tree >>& $log
foreach dir ( steps1 steps2 )
    set bad=0
    foreach foo ( $orgFiles )
        cmp -s $foo $dir/$foo:t
        if ($status != 0) @ bad++
    end
    if ($bad == 0) then
        echo "  pass  $dir"
    else
        echo "  FAIL  $dir, $bad files not restored"
        @ failCnt++
    endif
end
diff -r $org/dir1 tree/dir1 >& tree.diff
if ($status == 0 && $plain == 0) then
    echo "  pass  directories"
else
    echo "  FAIL  directories, $plain names not hidden, see tree.diff"
    @ failCnt++
endif

echo "--- Mixed actions and existing files are refused"
mkdir mixed exists
cp $org/test.png mixed/
"$llbin22" -encrypt -unhide mixed >>& $log
"$llbin22" -encrypt -decrypt mixed >>& $log
cp $org/test.png exists/
cp $org/test.jpg exists/test.gpo.b22
"$llbin22" -encrypt exists >>& $log
cmp -s $org/test.png mixed/test.png && cmp -s $org/test.png exists/test.png && cmp -s $org/test.jpg exists/test.gpo.b22
if ($status == 0) then
    echo "  pass  refused"
else
    echo "  FAIL  refused"
    @ failCnt++
endif

echo "--- Short -ex= is excludeFile, not extension"
mkdir exclude
cp $org/test.png $org/test.jpg exclude/
"$llbin22" '-ex=*.jpg' -encrypt exclude >>& $log
if (-e exclude/test.jpg && -e exclude/test.gpo.b22) then
    echo "  pass  exclude"
else
    echo "  FAIL  exclude"
    @ failCnt++
endif

echo "--- Invalid options leave files alone"
mkdir invalid
cp $org/test.png invalid/
foreach opt ( -ext= -ext=. -ext=a.b -ext=a/b -key= )
    "$llbin22" $opt -encrypt invalid >>& $log
    cmp -s $org/test.png invalid/test.png
    if ($status == 0) then
        echo "  pass  $opt"
    else
        echo "  FAIL  $opt"
        @ failCnt++
    endif
end

cd $root
echo
if ($failCnt != 0) then
    echo "FAILED $failCnt tests, see $run"
    exit 1
endif
rm -rf $run
echo "All tests passed"
exit 0
