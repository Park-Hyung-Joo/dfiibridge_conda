package SessionTests;

use boolean;
use Data::Compare;

use DfiiBridgeCore;
use File::Tempdir;

use Test::More;
use Test::Exception;
use base qw(Test::Class);

use JSON;
use Data::Dumper;

my $dummySession = nil;
my $userHomePath = nil;

sub setup : Test(setup)
{
    $dummySession = new DfiiBridgeCore::Session("Dummy", 13, "noKey");
    $userHomePath = File::Tempdir->new();
    $ENV{'HOME'} = $userHomePath->name;
}


sub test_default_constructor : Test(6)
{
    $aSession = new DfiiBridgeCore::Session();
    ok(defined $aSession);

    is(DfiiBridgeCorec::Session_key_get($aSession), "");
    is(DfiiBridgeCorec::Session_version_get($aSession), "1.0.0");
    is(DfiiBridgeCorec::Session_hostname_get($aSession), "");
    is(DfiiBridgeCorec::Session_port_get($aSession), -1);
    is($aSession->is_valid(), '');
};

sub test_constructor : Test(14)
{

    {
        # user data and version are optional
        $aSession = new DfiiBridgeCore::Session("myHost", 4711, "ourKey");
        ok(defined $aSession);

        is(DfiiBridgeCorec::Session_key_get($aSession), "ourKey");
        is(DfiiBridgeCorec::Session_version_get($aSession), "1.0.0");
        is(DfiiBridgeCorec::Session_hostname_get($aSession), "myHost");
        is(DfiiBridgeCorec::Session_port_get($aSession), 4711);
        is($aSession->is_valid(), true);

        $user_data = DfiiBridgeCorec::Session_userdata_get($aSession);
        is(DfiiBridgeCorec::SSmap_empty($user_data), true);
   }

     {
        # user data and version are optional

        $aSession = new DfiiBridgeCore::Session("myHost", 4711, "ourKey", "myVersion");
        ok(defined $aSession);

        is(DfiiBridgeCorec::Session_key_get($aSession), "ourKey");
        is(DfiiBridgeCorec::Session_version_get($aSession), "myVersion");
        is(DfiiBridgeCorec::Session_hostname_get($aSession), "myHost");
        is(DfiiBridgeCorec::Session_port_get($aSession), 4711);
        is($aSession->is_valid(), true);

        $user_data = DfiiBridgeCorec::Session_userdata_get($aSession);
        is(DfiiBridgeCorec::SSmap_empty($user_data), true);
    }
};


sub test_from_string : Test(11)
{
    $aSession = nil;

    $my_json =  JSON->new->utf8->space_after->encode({version => newVersion, hostname => yourHorst, key => myKey, port => 718});

    lives_ok{$aSession = DfiiBridgeCorec::Session_from_string($my_json)};
    ok(defined $aSession);

    is(DfiiBridgeCorec::Session_key_get($aSession), "myKey");
    is(DfiiBridgeCorec::Session_version_get($aSession), "newVersion");
    is(DfiiBridgeCorec::Session_hostname_get($aSession), "yourHorst");
    is(DfiiBridgeCorec::Session_port_get($aSession), 718);
    is($aSession->is_valid(), true);

    $my_json = JSON->new->utf8->space_after->encode({version => newVersion,
                                        hostname => yourHorst, key => myKey, port => 718,
                                        userdata => {key => value }});

    lives_ok{$aSession = DfiiBridgeCorec::Session_from_string($my_json)};
    ok(defined $aSession);

    $user_data = DfiiBridgeCorec::Session_userdata_get($aSession);
    is(DfiiBridgeCorec::SSmap_size($user_data), 1);
    is(DfiiBridgeCorec::SSmap_get($user_data, key), "value");
};

sub test_from_string_error_cases : Test(6)
{
    $aSession = nil;

    $my_json =  JSON->new->utf8->space_after->encode({});
    throws_ok{$aSession = DfiiBridgeCorec::Session_from_string($my_json)} "/Hostname is not defined in json string/";
    is($aSession, nil);

    $my_json =  JSON->new->utf8->space_after->encode({hostname => yourHorst});
    throws_ok{$aSession = DfiiBridgeCorec::Session_from_string($my_json)} "/Port is not defined in json string/";
    is($aSession, nil);

    $my_json =  JSON->new->utf8->space_after->encode({hostname => yourHorst, port => 981});
    throws_ok{$aSession = DfiiBridgeCorec::Session_from_string($my_json)} "/Key is not defined in json string/";
    is($aSession, nil);

}

sub test_set_user_data : Test(7)
{
    $aSession = new DfiiBridgeCore::Session();
    ok(defined $aSession);

    $my_userdata = DfiiBridgeCorec::new_SSmap();

    lives_ok{DfiiBridgeCorec::SSmap_set($my_userdata, 'k1', 'value1')};
    lives_ok{DfiiBridgeCorec::SSmap_set($my_userdata, 'k2', 'value2')};

    lives_ok{$aSession->set_userdata($my_userdata)};

    $userdata = DfiiBridgeCorec::Session_userdata_get($aSession);
    is(DfiiBridgeCorec::SSmap_size($userdata), 2);
    is(DfiiBridgeCorec::SSmap_get($userdata, 'k2'), 'value2');
    is(DfiiBridgeCorec::SSmap_get($userdata, 'k1'), 'value1');

};


Test::Class->runtests;