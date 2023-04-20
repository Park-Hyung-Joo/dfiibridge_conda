package CoreSessionManagerTests;

use boolean;
use Data::Compare;

use DfiiBridgeCore;
use File::Tempdir;
use JSON;

use Test::More;
use Test::Exception;
use base qw(Test::Class);

binmode STDOUT, ":utf8";
use utf8;

my $dummySession = nil;
my $userHomePath = nil;

sub write_json_file
{
    my ($my_json, $file_name) = @_;

    open my $fh, ">", $file_name;
    print $fh encode_json($my_json);
    close $fh;
}

sub setup : Test(setup)
{
    $dummySession = new DfiiBridgeCore::Session("Dummy", 13, "noKey");
    $userHomePath = File::Tempdir->new();
    $ENV{'HOME'} = $userHomePath->name;
}

sub test_constructor : Test(3)
{
    $csm = new DfiiBridgeCore::CoreSessionManager();
    $expectedRootDir = $userHomePath->name . "/.dfiiBridge";

    ok(defined $csm );
    is($csm->get_root_directory(), $expectedRootDir);
    is(DfiiBridgeCore::CoreSessionManager::default_root_directory(), $expectedRootDir);

};

sub test_get_session_file_path : Test(6)
{
    $csm = new DfiiBridgeCore::CoreSessionManager();
    ok(defined $csm );
    ok(defined $dummySession);

    {
        $session_file = $userHomePath->name . "/.dfiiBridge/Infineon_718.json";
        # using an empty or not reachable host name should raise a runtime error
        #  when the check flag is set
        lives_ok{$csm->get_session_file_path("Infineon", 718, false), $session_file};
        throws_ok{$csm->get_session_file_path("", 981, true)} "/_981.json does not exists/";
    }
    {
        $session_file = $userHomePath->name ."/.dfiiBridge/Dummy_13.json";
        lives_ok{$csm->get_session_file_path($dummySession, false), $session_file};
        throws_ok{$csm->get_session_file_path($dummySession, true)}  "/Dummy_13.json does not exists/";
    }
};

sub test_get_session : Test(8)
{
    $csm = new DfiiBridgeCore::CoreSessionManager();

    ok(defined $csm );
    ok(defined $dummySession);
    lives_ok{$csm->write_as_json($dummySession)};

    $session_file = $userHomePath->name ."/.dfiiBridge/Dummy_13.json";

    $aSession = nil;
    lives_ok{$aSession = $csm->get_session($session_file, false)};
    ok(defined $aSession);
    Compare( $aSession, $dummySession);

    $aSession = nil;
    # the dummy session isn't reachable!
    throws_ok{$aSession = $csm->get_session($session_file, true)} "/is dead/";
    is($aSession, nil);
}

# Verify that the error in CoreSessionManager::get_session works, especially the check
# for the required keywords

sub test_get_session_error_handling : Test(9)
{
    $csm = new DfiiBridgeCore::CoreSessionManager();
    ok(defined $csm );

    # try to get a non existing session
    $result = nil;
    $session_file = $userHomePath->name ."/.dfiiBridge/Dummy_13.json";
    throws_ok{$result = $csm->get_session($session_file)} "/Path \Q($session_file)\E to the session does not exist!/", 'Runtime exception has not been thrown!';
    # is($result->port, -1);

    $session_file_with_errors = $userHomePath->name ."/.dfiiBridge/Errors.json";

    {
        my $myJson ={};
        write_json_file($myJson, $session_file_with_errors);
        throws_ok{$aSession = $csm->get_session($session_file_with_errors)} "/Hostname is not defined in $session_file_with_errors/";
    }

    {
        my $myJson = {"hostname" => "theHost"};
        write_json_file($myJson, $session_file_with_errors);
        throws_ok{$aSession = $csm->get_session($session_file_with_errors)} "/Port is not defined in $session_file_with_errors/";
    }

    {
        my $myJson = {"hostname" => "theHost", "port" => 519};
        write_json_file($myJson, $session_file_with_errors);
        throws_ok{$aSession = $csm->get_session($session_file_with_errors)} "/Version is not defined in $session_file_with_errors/";
    }

    {
        my $myJson = {"hostname" => "theHost", "port" => 519, "version" => "4711"};
        write_json_file($myJson, $session_file_with_errors);
        throws_ok{$aSession = $csm->get_session($session_file_with_errors)} "/Key is not defined in $session_file_with_errors/";
    }

    {
        my $myJson = {"hostname" => "theHost", "port" => 519, "version" => "4711", "key" => "hole"};
        write_json_file($myJson, $session_file_with_errors);
        throws_ok{$aSession = $csm->get_session($session_file_with_errors)} "/Version of the session: 4711 did not match with DFIIBRIDGE version: 1.0.0/";
    }
}


Test::Class->runtests;
