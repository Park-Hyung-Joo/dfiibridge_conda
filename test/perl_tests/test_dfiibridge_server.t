
package DfiiBridgeServerTests;

use boolean;
use Data::Compare;
use JSON;
use Sys::Hostname;

use DfiiBridgeCore;
use File::Tempdir;

use Test::More;
use Test::Exception;
use base qw(Test::Class);

my $userHomePath = nil;

sub setup : Test(setup) 
{
    $userHomePath = File::Tempdir->new();
    $ENV{'HOME'} = $userHomePath->name;
}

sub test_default_constructor : Test(5) 
{

    $aServer = new DfiiBridgeCore::DfiiBridgeServer();
    ok(defined $aServer);

    ok($aServer->get_hostname(), hostname);
    $name = $userHomePath->name;
    like($aServer->get_session_file_path(), qr/$name/);
    like($aServer->get_session_file_path(), qr/$hostname/);
    cmp_ok($aServer->get_port(), '>', 1); 
    
}

sub test_constructor_with_userdata : Test(8) 
{   
    $server_userdata = DfiiBridgeCorec::new_SSmap();
    lives_ok{DfiiBridgeCorec::SSmap_set($server_userdata, 'key1', 'value1')};
    lives_ok{DfiiBridgeCorec::SSmap_set($server_userdata, 'key2', 'value2')};

    $aServer = new DfiiBridgeCore::DfiiBridgeServer($server_userdata);
    ok(defined $aServer);

    ok($aServer->get_hostname(), hostname);
    $name = $userHomePath->name;
    like($aServer->get_session_file_path(), qr/$name/);
    like($aServer->get_session_file_path(), qr/$hostname/);
    cmp_ok($aServer->get_port(), '>', 1); 

    ok($server_userdata,  DfiiBridgeCorec::Session_userdata_get($aServer->get_session()));
}


sub test_gen_random_key : Test(5) 
{
    $aServer = new DfiiBridgeCore::DfiiBridgeServer();
    ok(defined $aServer);
    
    $new_key = "";
    lives_ok{$new_key = $aServer->gen_random_key(0)};
    is(length($new_key), 0);

    lives_ok{$new_key = $aServer->gen_random_key(13)};
    is(length($new_key), 13);
    
};



Test::Class->runtests;